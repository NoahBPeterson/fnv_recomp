#!/usr/bin/env python3
"""Merge pull requests that pass every check, without a maintainer: the auto-merge bot (.github/workflows/automerge.yml).

  python3 tools/ci/automerge.py --repo OWNER/NAME [--dry-run]       needs gh and GH_TOKEN

A pull request into main is merged (squashed) when all of these hold:
- it is open, not a draft, has no `hold` label, and GitHub sees no conflict;
- its latest `match` and `gate` checks both passed, in one run of match.yml (with the `approved` label, which only
  the maintainer gives, `match` alone: the maintainer has waived the gate, never identity);
- that run checked GitHub's test merge of the pull request's current head with main's current tip (the run's commits
  artifact): when main has moved on since, the run is started again and the pull request waits for it;
- the last check of main itself (match.yml on main) did not fail: when it did, nothing is merged until it is fixed.
One pull request is merged per run (the oldest first): every other one is then checked again against the new main,
so two changes that each pass alone but not together cannot both land. The merge names the head it was checked at
(--match-head-commit), so a push after the check stops it. After a merge the bot starts match.yml on main (the
change as merged) and site.yml, because a merge made with the workflow's own token does not start them by itself.
Standard library only.
"""
import argparse, io, json, re, subprocess, sys, zipfile


def gh(*args, check=True):
    r = subprocess.run(["gh", *args], capture_output=True, text=True)
    if check and r.returncode:
        raise RuntimeError("gh %s: %s" % (" ".join(args[:3]), r.stderr.strip()))
    return r.stdout


def api(path, *extra):
    return json.loads(gh("api", path, *extra) or "null")


def run_commits(repo, run_id):
    """the commits artifact of a match.yml run: {base, head, pr_head, pr}, or None"""
    arts = api("repos/%s/actions/runs/%d/artifacts" % (repo, run_id)).get("artifacts", [])
    art = next((a for a in arts if a["name"] == "commits" and not a["expired"]), None)
    if not art:
        return None
    raw = subprocess.run(["gh", "api", "repos/%s/actions/artifacts/%d/zip" % (repo, art["id"])],
                         capture_output=True, check=True).stdout
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        return json.loads(z.read("commits.json"))


def checks(pr):
    """{check name: (conclusion, run id)} of the latest check runs on the pull request"""
    out = {}
    for c in pr.get("statusCheckRollup") or []:
        if c.get("__typename") != "CheckRun" or c.get("workflowName") != "match":
            continue
        m = re.search(r"/actions/runs/(\d+)", c.get("detailsUrl") or "")
        out[c["name"]] = ((c.get("conclusion") or c.get("status") or "").upper(), int(m.group(1)) if m else None,
                          c.get("startedAt") or "")
    return out


def main_ok(repo):
    """whether the match job of main's last finished check passed (None: there is none yet). Only match: main's
    identity with the game is what a broken merge would lose; the gate judges pull requests only."""
    runs = api("repos/%s/actions/workflows/match.yml/runs?branch=main&status=completed&per_page=20" % repo)
    for r in runs.get("workflow_runs", []):
        if r["event"] in ("push", "workflow_dispatch") and r["head_branch"] == "main":
            jobs = api("repos/%s/actions/runs/%d/jobs?per_page=100" % (repo, r["id"])).get("jobs", [])
            job = next((j for j in jobs if j["name"] == "match"), None)
            if job is None or job["conclusion"] in (None, "skipped", "cancelled"):
                continue
            return job["conclusion"] == "success"
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", required=True)
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    repo = a.repo
    if main_ok(repo) is False:
        print("the last check of main failed: nothing is merged until main passes again")
        return 0
    tip = api("repos/%s/commits/main" % repo)["sha"]
    prs = json.loads(gh("pr", "list", "--repo", repo, "--base", "main", "--state", "open", "--limit", "200", "--json",
                        "number,isDraft,labels,headRefOid,mergeable,createdAt,statusCheckRollup,title"))
    for pr in sorted(prs, key=lambda p: p["createdAt"]):
        n = pr["number"]
        why = None
        if pr["isDraft"]:
            why = "a draft"
        elif any(l["name"] == "hold" for l in pr["labels"]):
            why = "on hold"
        elif pr["mergeable"] == "CONFLICTING":
            why = "conflicts with main"
        c = checks(pr)
        approved = any(l["name"] == "approved" for l in pr["labels"])
        if not why:
            states = {k: c.get(k, ("MISSING", None, ""))[0] for k in (("match",) if approved else ("match", "gate"))}
            if any(s in ("", "QUEUED", "IN_PROGRESS", "PENDING", "WAITING") for s in states.values()):
                why = "checks still running"
            elif any(s != "SUCCESS" for s in states.values()):
                why = "checks: %s" % ", ".join("%s %s" % kv for kv in sorted(states.items()))
            elif not approved and c["match"][1] != c["gate"][1]:
                why = "match and gate come from different runs"
        if why:
            print("#%d: %s" % (n, why))
            continue
        run_id = c["match"][1]
        commits = run_commits(repo, run_id)
        if not commits or commits.get("pr_head") != pr["headRefOid"]:
            print("#%d: the check was not made at the current head" % n)
            continue
        if commits.get("base") != tip:
            print("#%d: checked against %s, main is now %s: checking again" % (n, (commits.get("base") or "?")[:10], tip[:10]))
            if not a.dry_run:
                gh("run", "rerun", str(run_id), "--repo", repo, check=False)
            continue
        print("#%d: %s against main %s: merging" % (n, "match passed (gate waived: approved)" if approved
                                                     else "every check passed", tip[:10]))
        if a.dry_run:
            return 0
        gh("pr", "merge", str(n), "--repo", repo, "--squash", "--match-head-commit", pr["headRefOid"])
        gh("workflow", "run", "match.yml", "--repo", repo, "--ref", "main", check=False)
        gh("workflow", "run", "site.yml", "--repo", repo, "--ref", "main", check=False)
        return 0
    print("nothing to merge")
    return 0


if __name__ == "__main__":
    sys.exit(main())
