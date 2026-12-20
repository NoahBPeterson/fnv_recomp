#!/usr/bin/env python3
"""Run on Windows: py -3 -B tools/test_index_provider_families.py."""
import gzip
import hashlib
import json
from pathlib import Path
import tempfile
import unittest

from compare_arch_symbols import TARGETS
from index_provider_families import LINK_MODE, build_object_resolver, emit_families, parse_diagnostic, run, vetted_records

P86='?Provider@@YAXPAH@Z'
P64='?Provider@@YAXPEAH@Z'
A86='?Other@@YAHPAH@Z'
A64='?Other@@YAHPEAH@Z'
D86='?Duplicate@@3PADA'
D64='?Duplicate@@3PEADEA'


def read_gzip(path):
    with gzip.open(path,'rt',encoding='ascii') as f:
        return list(map(json.loads,f))


def write_json(path,value):
    path.write_text(json.dumps(value),encoding='ascii')


class DiagnosticTests(unittest.TestCase):
    def test_exact_link_forms(self):
        self.assertEqual(parse_diagnostic('0010-mine.obj : error LNK2019: unresolved external symbol "int __cdecl W(int (*)(void))" (?W@@YAHAX@Z) referenced in function "void __cdecl T(void)" (?T@@YAXXZ)'),
                         ('unresolved','?W@@YAHAX@Z','0010-mine.obj',None,'?T@@YAXXZ'))
        self.assertEqual(parse_diagnostic('"C:\\space dir\\lib.lib(thing.obj)" : error LNK2001: unresolved external symbol __imp_Thing'),
                         ('unresolved','__imp_Thing','"C:\\space dir\\lib.lib(thing.obj)"',None,None))
        self.assertEqual(parse_diagnostic('mine.obj : error LNK2005: "int vftable" (??_7T@@6B@) already defined in lib.lib(other.obj)'),
                         ('duplicate_definitions','??_7T@@6B@','mine.obj','lib.lib(other.obj)',None))
        self.assertIsNone(parse_diagnostic('mine.obj : error LNK2001: unresolved external symbol "int looks_like_a_name(void)"'))
        self.assertIsNone(parse_diagnostic('mine.obj : error LNK2019: unresolved external symbol _no_referrer'))

    def test_omitted_and_source_mapping(self):
        build={'target':TARGETS['x86'],'syntax_only':False,'failed':0,'passed':2,
               'results':[{'index':i,'source':'src/s.cpp','error':None,'object':f'c:/work/000{i}-s.obj'} for i in (1,2)]}
        one={'source':'src/s.cpp','omitted_index':1,'retained_index':2}
        report={'native_support':['d:/native/fnv_s.obj'],'repeated_units_omitted':[one],'link_input_object_count':1}
        resolve, retained = build_object_resolver(build,report,'x86',{1:'src/s.cpp',2:'src/s.cpp'})
        self.assertEqual(retained,{2})
        self.assertEqual(resolve('0002-s.obj')['source'],'src/s.cpp')
        for name in ('0001-s.obj','sdk.lib(0002-s.obj)','z:/other/0002-s.obj'):
            self.assertNotIn('recipe_index',resolve(name))
        self.assertEqual(resolve('fnv_s.obj')['origin'],'native_support_object')
        one['retained_index']=1
        with self.assertRaises(ValueError):
            build_object_resolver(build,report,'x86',{1:'src/s.cpp',2:'src/s.cpp'})

    def test_vetted_shape_and_duplicates(self):
        record={'arch':'x64','raw_symbol':A64,'original_pc_address':'0X11','provider_recipe_index':2,
                'provider_symbol':P86,'evidence_reference':'fixture:18','reviewer':'independent reviewer name'}
        with self.assertRaises(ValueError):
            vetted_records({'schema':1,'records':[record]})
        record['original_pc_address']='0x401010'
        v=vetted_records({'schema':1,'records':[record]})
        self.assertEqual(v[('x64',A64)][0]['original_pc_address'],'0x00401010')
        with self.assertRaises(ValueError):
            vetted_records({'schema':1,'records':[record,record]})

    def fixture(self, p):
        manifest=p/'units.json'
        write_json(manifest,{'units':[
            {'source':'src/caller.cpp','symbols':{P86:'0x401010',A86:'0x401010'},'functions':[]},
            {'source':'src/owner.cpp','symbols':{A86:'0x401020'},
             'functions':[{'symbol':P86,'address':'0x401010','size':42},
                          {'symbol':'?AnotherFold@@YAXXZ','address':'0x401020','size':3,
                           'fold_aliases':['?NotTheSameFunction@@YAXXZ']}]},
        ]})
        for arch, names in [('x86',(P86,A86,D86)),('x64',(P64,A64,D64))]:
            strict=p/f'strict-{arch}'
            strict.mkdir()
            objects=p/f'objects-{arch}'
            objects.mkdir()
            provider, other, dup=names
            b=objects/'report.json'
            write_json(b, {'target':TARGETS[arch],'failed':0,'passed':2,'syntax_only':False,
                           'results':[{'index':i,'source':f'src/{stem}.cpp','error':None,
                                       'object':str(objects/f'000{i}-{stem}.obj')} for i,stem in [(1,'caller'),(2,'owner')]]})
            write_json(strict/'report.json',{'target':TARGETS[arch],'mode':LINK_MODE,'root':'WinMain',
                       'build_report':str(b),'unresolved':{provider:2,other:1},'duplicate_definitions':{dup:1},
                       'override_reports':[],'native_support':[],'repeated_units_omitted':[],'link_input_object_count':2})
            write_json(strict/'startup-frontier.json',{'root':'WinMain','depth':6,'stops':[
                {'symbol':provider,'depth':2,'sites':[{'object':'0001-caller.obj','section':10,'offset':4}]},
                {'symbol':'_external','depth':3,'sites':[]}]})
            (strict/'link.log').write_text(
                f'0001-caller.obj : error LNK2019: unresolved external symbol "actual display" ({provider}) referenced in function _caller\n'
                f'0001-caller.obj : error LNK2001: unresolved external symbol {provider}\n'
                f'0001-caller.obj : error LNK2001: unresolved external symbol {other}\n'
                f'0001-caller.obj : error LNK2005: {dup} already defined in 0002-owner.obj\n',
                encoding='ascii')
        return manifest

    def test_full_inventory_hashes_serial_counts_and_ambiguity(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)
            m=self.fixture(p)
            old={f:f.read_bytes() for f in p.rglob('*') if f.is_file()}
            o=p/'out'
            summary=run(m,p,o)
            self.assertEqual(old,{k:k.read_bytes() for k in old})
            self.assertEqual(summary['input_sha256']['manifest'],hashlib.sha256(old[m]).hexdigest())
            for arch, provider,other,dup in [('x86',P86,A86,D86),('x64',P64,A64,D64)]:
                rows={r['raw_symbol']:r for r in read_gzip(o/f'{arch}-unresolved.jsonl.gz')}
                self.assertEqual(set(rows),{provider,other})
                r=rows[provider]
                self.assertIn('void __cdecl Provider(',r['display_signature'])
                self.assertEqual(len(r['diagnostic_sites']),2)
                self.assertEqual(r['referring_objects'][0]['recipe_index'],1)
                self.assertEqual(r['frontier_stops'][0]['depth'],2)
                cand=r['original_pc_address_candidates'][0]
                self.assertEqual(cand['confidence_risk'],'corroborated_recipe_lead')
                self.assertEqual({x['mapping_kind'] for x in cand['mapping_evidence']},{'recipe_function','recipe_reference_binding'})
                self.assertEqual([r['original_pc_address'] for r in rows[other]['original_pc_address_candidates']],
                                 ['0x00401010','0x00401020'])
                self.assertEqual({r['confidence_risk'] for r in rows[other]['original_pc_address_candidates']},{'ambiguous_owner_or_signature'})
                d=read_gzip(o/f'{arch}-duplicate_definitions.jsonl.gz')
                self.assertEqual(d[0]['raw_symbol'],dup)
                self.assertEqual(d[0]['diagnostic_sites'][0]['already_defined_in']['source'],'src/owner.cpp')
            fam=read_gzip(o/'provider_review_queue.jsonl.gz')
            self.assertEqual({x['original_pc_address'] for x in fam},{'0x00401010','0x00401020'})
            self.assertEqual(fam[0]['target_spread'],['x64','x86'])
            with self.assertRaises(FileExistsError):
                run(m,p,o)

    def test_vetted_never_inherits_to_another_recipe_provider(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)
            m=self.fixture(p)
            recipe=json.loads(m.read_text())
            recipe['units'][0]['functions']=[{'symbol':'?Unrelated@@YAXXZ','address':'0x401010','size':10}]
            write_json(m,recipe)
            v=p/'vetted.json'
            row={'arch':'x64','raw_symbol':A64,'original_pc_address':'0x401010','provider_recipe_index':2,
                 'provider_symbol':P86,'evidence_reference':'fixture:original PC lookup','reviewer':'review A'}
            write_json(v,{'schema':1,'records':[row]})
            o=p/'out'
            run(m,p,o,v)
            found=[(f['recipe_provider']['symbol'],e['confidence_risk']) for f in read_gzip(o/'provider_review_queue.jsonl.gz')
                   for e in f['edges'] if f['original_pc_address']=='0x00401010' and e['arch']=='x64' and e['raw_symbol']==A64]
            self.assertEqual(dict(found),{P86:'review_supplied_evidence','?Unrelated@@YAXXZ':'ambiguous_owner_or_signature'})

    def test_single_address_does_not_join_different_spellings(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)
            m=self.fixture(p)
            recipe=json.loads(m.read_text())
            del recipe['units'][1]['symbols'][A86]
            write_json(m,recipe)
            o=p/'out'
            run(m,p,o)
            packet=read_gzip(o/'provider_review_queue.jsonl.gz')[0]
            self.assertEqual(packet['confidence_counts'],{'corroborated_recipe_lead':2,'shared_pc_address_only':2})
            self.assertEqual(packet['strong_lead_tu_span'],1)

    def test_omitted_vetted_target_cannot_boost_rank(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)/'families.jsonl.gz'
            shared={'sources':{'caller.cpp'},'strong_sources':set()}
            a={'arch':'x64','raw_symbol':A64,'referring_tu_count':1,
               'confidence_risk':'review_supplied_evidence','frontier_depth':None,
               'vetted_for_this_provider':True,'provider_recipe_row_retained_on_target':False}
            b={**a,'confidence_risk':'corroborated_recipe_lead','vetted_for_this_provider':False,
               'provider_recipe_row_retained_on_target':True}
            emit_families(p,{('0x00400000',1,'omitted'):{**shared,'provider':{'symbol':'omitted'},'edges':[a]},
                             ('0x00400100',2,'retained'):{**shared,'provider':{'symbol':'retained'},'edges':[b]}})
            self.assertEqual([r['recipe_provider']['symbol'] for r in read_gzip(p)],['retained','omitted'])

    def test_changed_link_log_is_rejected(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)
            m=self.fixture(p)
            l=p/'strict-x86'/'link.log'
            l.write_text(l.read_text().replace(f' symbol {A86}',f' symbol {P86}'),encoding='ascii')
            with self.assertRaisesRegex(ValueError,'do not reconstruct strict report'):
                run(m,p,p/'out')


if __name__=='__main__':
    unittest.main(verbosity=2)
