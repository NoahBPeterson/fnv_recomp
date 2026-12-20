#!/usr/bin/env python3
"""Contract tests for guarded serial strict-cycle verification (no compilers)."""
import tempfile
import unittest
from pathlib import Path

from run_strict_native_cycle import build_lock, delta, load, normalize_expected, validate_pair, write


class StrictCycleTests(unittest.TestCase):
    def test_lock_is_exclusive_and_released(self):
        with tempfile.TemporaryDirectory() as sandbox:
            root=Path(sandbox); lock=root/'cycle.lock'
            with build_lock(lock,root/'a'):
                self.assertEqual(load(lock)['output'],str(root/'a'))
                with self.assertRaises(FileExistsError):
                    with build_lock(lock,root/'b'):
                        self.fail('second coordinator acquired same lock')
            self.assertFalse(lock.exists())

    def test_exact_delta_ignores_occurrence_counts_but_not_changed_names(self):
        pre={'unresolved':{'old':4,'same':2},'duplicate_definitions':{'dup':3}}
        post={'unresolved':{'same':1,'new':1},'duplicate_definitions':{'dup2':3}}
        self.assertEqual(delta(pre,post), {
            'unresolved':{'added':['new'],'removed':['old']},
            'duplicate_definitions':{'added':['dup2'],'removed':['dup']},
        })

    def test_explicit_duplicate_delta_and_legacy_list(self):
        expected=normalize_expected({'x86':['b','a'],'x64':{
            'unresolved':{'removed':[],'added':[]},
            'duplicate_definitions':{'removed':['dup'],'added':[]},
        }})
        self.assertEqual(expected['x86']['unresolved']['removed'],['a','b'])
        self.assertEqual(expected['x64']['duplicate_definitions']['removed'],['dup'])
        for source in ({'x86':[]},{'x86':'word','x64':[]},{'x86':['x','x'],'x64':[]}):
            with self.assertRaises(ValueError):
                normalize_expected(source)

    @staticmethod
    def setup_target(root):
        root=root.resolve()
        obj=root/'objects-x86'; strict=root/'strict-x86'
        obj.mkdir(parents=True);strict.mkdir()
        target='i686-pc-windows-msvc'
        write(obj/'report.json',{'target':target,'syntax_only':False,'units':1,'passed':1,'failed':0,
                                 'results':[{'index':1,'source':'src/a.cpp','object':'a.obj','error':None}]})
        write(strict/'report.json',{'target':target,'mode':'strict Windows executable link','root':'_WinMain@16',
                                    'build_report':str(obj/'report.json'),'override_reports':[],
                                    'object_count':1,'link_input_object_count':1,'repeated_units_omitted':[],
                                    'return_code':1120,'image':None,'unresolved':{'a':1},'duplicate_definitions':{}})
        write(strict/'startup-frontier.json',{'root':'_WinMain@16','depth':6})
        return obj/'report.json',strict/'report.json',strict/'startup-frontier.json'

    def test_validate_pair_rejects_dropped_recipe_or_inconsistent_artifact(self):
        with tempfile.TemporaryDirectory() as sandbox:
            base=Path(sandbox)/'base'; fresh=Path(sandbox)/'fresh'
            self.setup_target(base)
            obj,link,frontier=self.setup_target(fresh)
            validate_pair(base,fresh,'x86',1)
            for file,k,value in (
                (obj,'passed',0),
                (obj,'results',[{'index':1,'source':'src/changed.cpp','object':'a.obj','error':None}]),
                (link,'build_report',str(base/'objects-x86'/'report.json')),
                (link,'override_reports',['other.json']),
                (link,'link_input_object_count',0),
                (link,'image','unexpected.exe'),
                (frontier,'root','another_start'),
                (frontier,'depth',1),
            ):
                pristine=load(file);write(file,{**pristine,k:value})
                with self.subTest(key=k),self.assertRaises(ValueError):
                    validate_pair(base,fresh,'x86',1)
                write(file,pristine)
            with self.assertRaises(ValueError):
                validate_pair(base,fresh,'x86',0)


if __name__=='__main__':
    unittest.main(verbosity=2)
