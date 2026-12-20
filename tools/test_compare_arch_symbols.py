#!/usr/bin/env python3
"""Adversarial normalization controls. Run on Windows: py -3 -B tools/test_compare_arch_symbols.py"""
import json
import tempfile
import unittest
from pathlib import Path

from compare_arch_symbols import Undecorator, compare, load_report
class CompareTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.und = Undecorator()
    def rows(self,left,right):
        rows=[]
        d=lambda ns: {s:i+1 for i,s in enumerate(ns)}
        a,b=d(left),d(right)
        summary=compare(a,b,self.und,rows.append)
        for side,orig in (('x86',a),('x64',b)):
            listing=[x for row in rows for x in row[side]]
            self.assertEqual(len(listing),len(orig))
            self.assertEqual({x['raw']:x['count'] for x in listing},orig)
        self.assertEqual(summary['exact_raw']['shared'],len(a.keys()&b.keys()))
        return rows
    def pair(self,a,b,status):
        rows=self.rows([a],[b])
        self.assertEqual([r['status'] for r in rows],[status],rows)
    def different(self,a,b):
        rows=self.rows([a],[b])
        self.assertFalse(any(r['status'] in ('cpp_spelling_pair','c_linkage_only','x86_convention_erased_candidate','raw_identical') for r in rows))
    def test_native_pointer_and_nested_reference(self):
        self.pair('?f@@YAXPAPAHAAH@Z','?f@@YAXPEAPEAHAEAH@Z','cpp_spelling_pair')
    def test_default_method_and_cv(self):
        for x,y in [('QAE','QEAA'),('QBE','QEBA'),('QCE','QECA'),('QDE','QEDA')]:
            self.pair('?f@C@@'+x+'HXZ','?f@C@@'+y+'HXZ','cpp_spelling_pair')
        self.different('?f@C@@QBEHXZ','?f@C@@QEAAHXZ')
    def test_signature_differences(self):
        for a,b in [('?f@@YAXPAH@Z','?f@@YAXPEAI@Z'),
                    ('?f@@YAXPAH@Z','?f@@YAXPEBH@Z'),
                    ('?f@@YAXPAH@Z','?f@@YAXAEAH@Z'),
                    ('?f@@YAXPAH@Z','?f@@YAXPEAPEAH@Z'),
                    ('?f@@YAHH@Z','?f@@YAMH@Z'),
                    ('?f@@YAXI@Z','?f@@YAX_K@Z'),
                    ('?f@A@@QAEXH@Z','?f@B@@QEAAXH@Z'),
                    ('?f@@YAXPAUThing@@@Z','?f@@YAXPEAVThing@@@Z'),
                    ('?f@@YAXP6GXH@Z@Z','?f@@YAXP6AXH@Z@Z'),
                    ('?f@@YAXPEAH@Z','?f@@YAXPAH@Z')]:
            with self.subTest(a=a,b=b): self.different(a,b)
    def test_c_conventions_and_import_fence(self):
        self.pair('__imp__Thing@8','__imp_Thing','c_linkage_only')
        self.pair('_Thing','Thing','c_linkage_only')
        self.different('__imp__Thing@8','Thing')
        self.different('Thing@@8','Thing@@12')
        r=self.rows(['_Thing','_Thing@8','@Thing@4'],['Thing'])
        self.assertEqual(r[0]['status'],'ambiguous')
    def test_global_convention_collapse_only_weak(self):
        self.pair('?fn@@YGHPAH@Z','?fn@@YAHPEAH@Z','x86_convention_erased_candidate')
        self.pair('?fn@@YIHPAH@Z','?fn@@YAHPEAH@Z','x86_convention_erased_candidate')
        r=self.rows(['?fn@@YGHPAH@Z','?fn@@YAHPAH@Z'],['?fn@@YAHPEAH@Z'])
        self.assertEqual(r[0]['status'],'ambiguous')
    def test_array_display_collision(self):
        # UNDNAME_COMPLETE itself loses the top-level P/Q distinction on these.
        a=['?DAT_011f9140@@3PBXB','?DAT_011f9140@@3QBXB']
        b=['?DAT_011f9140@@3PEBXEB','?DAT_011f9140@@3QEBXEB']
        self.assertEqual(self.rows(a,b)[0]['status'],'ambiguous')
        self.pair(a[0],b[1],'unverified_pair')
    def test_hidden_identity_and_bad_names(self):
        self.different('??_C@_0M@X@foo@','??_C@_0M@Y@foo@')
        self.different('?f@?A0x123@@YAHH@Z','?f@?A0x124@@YAHH@Z')
        self.different('?bad??raw','?bad???raw')
        self.pair('?bad??raw','?bad??raw','raw_identical')
    def test_report_gate(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)/'report.json'
            p.write_text(json.dumps({'target':'i686-pc-windows-msvc','mode':'probe','unresolved':{},'duplicate_definitions':{}}))
            with self.assertRaises(ValueError): load_report(p,'x86')
            p.write_text(json.dumps({'target':'i686-pc-windows-msvc','mode':'strict Windows executable link','unresolved':{},'duplicate_definitions':{}}))
            with self.assertRaises(ValueError): load_report(p,'x64')
            self.assertEqual(len(load_report(p,'x86')[1]),64)
if __name__=='__main__':
    unittest.main(verbosity=2)
