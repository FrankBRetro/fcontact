import glob, os, shutil, subprocess, sys, tempfile, unittest

SPASM, PRG = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
NAME = os.path.basename(PRG)
WORK = tempfile.mkdtemp(prefix='gem')
EMU = os.path.join(WORK, 'emu68')


class App(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(dir=WORK)
        os.mkdir(os.path.join(self.d, 'CLIPBRD'))
        shutil.copy(PRG, os.path.join(self.d, NAME))

    def put(self, n, s):
        p = os.path.join(self.d, n)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'wb') as f:
            f.write(s if isinstance(s, bytes) else s.replace('\n', '\r\n').encode('latin-1'))

    def get(self, n, how='latin-1'):
        with open(os.path.join(self.d, n), 'rb') as f:
            s = f.read()
        return s.decode(how).replace('\r\n', '\n') if how else s

    def there(self, n):
        return os.path.exists(os.path.join(self.d, n))

    def run_(self, script, *args, multi=True, limit=9000, **env):
        self.put('../s', script)
        e = dict(os.environ, EMU_LONG='1', **{k: str(v) for k, v in env.items()})
        if multi:
            e.update(EMU_MULTI='1', EMU_MINT='1')
        r = subprocess.run([EMU, '-max', str(limit), '-gem', '../s', NAME, *args], cwd=self.d, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        out = r.stdout.decode('latin-1')
        for p in glob.glob(os.path.join(self.d, '*.ppm')):
            if os.environ.get('SHOTS'):
                shutil.copy(p, os.path.join(os.environ['SHOTS'], self._testMethodName + '-' + os.path.basename(p)))
            os.remove(p)
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn('left open', out)
        return out

    MODES = {}, {'EMU_MONO': 1}, {'EMU_FONT': '8x8'}, {'EMU_FONT': '10x20'}

SAMPLE = '''BEGIN:VCARD
VERSION:3.0
UID:a1
N:Smith;Ann;;;
FN:Ann Smith
ORG:Clyde Boats
TITLE:Engineer
CATEGORIES:Friends,Boats
BDAY:1962-08-15
TEL;TYPE=CELL:07700 900123
TEL;TYPE=HOME:0141 496 0100
EMAIL;TYPE=HOME:ann@example.com
ADR;TYPE=HOME:;;12 High Street;Glasgow;;G1 1AA;Scotland
NOTE:Likes the sea\\, and tea
X-PET:Rex
END:VCARD
BEGIN:VCARD
VERSION:3.0
UID:a2
N:Müller;Jörg;;;
FN:Jörg Müller
CATEGORIES:Atari
TEL;TYPE=WORK:+49 30 23125 001
BDAY:19700102
ADR;TYPE=WORK:;;Hauptstraße 5;Berlin;;10115;Germany
END:VCARD
BEGIN:VCARD
VERSION:3.0
UID:a3
FN:The Ferry Office
ORG:The Ferry Office
TEL:0141 496 0199
END:VCARD
'''


class Tests(App):
    def setUp(self):
        super().setUp()
        self.put('FCONTACT.VCF', SAMPLE.replace('\n', '\r\n').encode())

    def rexx(self, *pairs, **more):             # commands with their answers
        s = ''
        for p in pairs:
            c, want = p if isinstance(p, tuple) else (p, None)
            rc = 0
            if c[0] == '!':
                rc, c = 10, c[1:]
            s += 'rexx %d %s\n' % (rc, c) + ('result %s\n' % want if want is not None else '')
        return self.run_(more.get('before', '') + s + more.get('end', 'rexx 0 QUIT\n'), EMU_REXX=1)

    def people(self, n='FCONTACT.VCF'):         # as dictionaries
        r = []
        for l in self.get(n, 'utf-8').replace('\n ', '').split('\n'):
            k, _, v = l.partition(':')
            if k == 'BEGIN':
                r.append({})
            elif k:
                r[-1][k] = v
        return r

    def test_look(self):
        for env in (*self.MODES, {'EMU_COLOURS': 256}):
            self.put('THEME.INF', 'Dune 3\r\n' if 'EMU_COLOURS' in env else 'Atari 0\r\n')
            self.run_('expect Smith, Ann\nclicktext Smith, Ann\nexpect 12 High Street\nexpect 15 August 1962\nshot a.ppm\nkey ^E\nexpect Surname\nshot b.ppm\nkey Undo\nkey ^Q\n', **env)

    def test_nothing_lost(self):                # what is read is written again, also what FContact does not know
        a = self.people()
        self.rexx('SETFIELD Note 1 Hello')
        b = self.people()
        self.assertEqual([p['UID'] for p in b], ['a2', 'a1', 'a3'])             # sorted
        ann, was = b[1], a[0]
        for k in was:
            self.assertEqual(ann[k], was[k], k)
        self.assertEqual(b[0]['FN'], 'Jörg Müller')
        self.assertEqual(b[0]['ADR;TYPE=WORK'], ';;Hauptstraße 5;Berlin;;10115;Germany')
        self.assertEqual(b[0]['BDAY'], '1970-01-02')
        self.assertEqual(b[0]['NOTE'], 'Hello')
        self.assertEqual((b[2]['ORG'], b[2]['N']), ('The Ferry Office', ';;;;'))

    def test_other_files(self):                 # as old telephones and Apple's program write them
        self.put('FCONTACT.VCF', '')
        self.put('A.VCF', b'BEGIN:VCARD\r\nVERSION:2.1\r\nN;CHARSET=UTF-8;ENCODING=QUOTED-PRINTABLE:M=C3=BCller;J=C3=B6rg\r\nTEL;CELL;PREF:123\r\nTEL;WORK;FAX:9\r\nNOTE;ENCODING=QUOTED-PRINTABLE:a long=\r\n note=21\r\nEND:VCARD\r\n'
                 b'BEGIN:VCARD\r\nVERSION:3.0\r\nFN:Ann Lee Bell\r\nitem1.TEL;type=pref:555\r\nitem1.X-ABLabel:Boat\r\nPHOTO;ENCODING=b;TYPE=JPEG:' + b'\r\n '.join([b'A' * 70] * 90) + b'\r\nEND:VCARD\r\nBEGIN:VCARD\r\nEND:VCARD\r\n')
        self.rexx(('IMPORT C:\\A.VCF', '=2'), ('FIELD Mobile 2', '=123'), ('FIELD Fax 2', '=9'), ('NAME 1', '=Ann Lee Bell'), ('FIELD Last 1', '=Bell'), ('FIELD Note 2', '=a long note!'), 'SETFIELD Groups 1 Boats')
        p = self.people()
        self.assertEqual(p[0]['PHOTO;ENCODING=b;TYPE=JPEG'], 'A' * 6300)
        self.assertEqual(p[1]['N'], 'Müller;Jörg;;;')
        self.put('B.VCF', 'nonsense')
        self.rexx('!IMPORT C:\\B.VCF', '!IMPORT C:\\C.VCF')

    def test_tables(self):
        self.rexx('EXPORT C:\\A.CSV', '!EXPORT C:\\NO\\A.CSV')
        rows = self.get('A.CSV').split('\n')
        self.assertTrue(rows[0].startswith('First,Last,Company,'))
        self.assertIn('"Friends,Boats"', rows[2])
        self.put('B.CSV', 'Surname;First name;E-mail address;Birth date;Zip\r\nBell;"Jo ""J""";jo@x;3.2.1980;10115\r\n;;;;\r\n')
        self.rexx(('IMPORT C:\\B.CSV', '=1'), ('FIELD Birthday Bell', '=1980-02-03'), ('FIELD First Bell', '=Jo "J"'), ('MAIL Bell', '=jo@x'))
        self.put('C.CSV', 'a,b\r\n1,2\r\n')
        self.rexx('!IMPORT C:\\C.CSV')

    def test_asking(self):                      # what other programs and scripts use
        self.rexx(('ADDRESS Ann Smith', '12 High Street'), ('ADDRESS ann high', 'G1 1AA'), '!ADDRESS Ferry', '!ADDRESS Nobody', ('ERROR', 'nobody like'), '!ADDRESS 141', ('WORKADDRESS 1', '10115'),
                  ('PHONE Smith', '=07700 900123'), ('FIND sea tea', '=2 Ann Smith'), ('FIND xyz', '='), ('LIST boats', '=2 Ann Smith'), ('COUNT', '=3'), ('GROUPS', 'Friends'), ('PERSON 2', 'Birthday=1962-08-15'), '!FIELD Shoe 1', ('BIRTHDAYS 30', '=1 2027-01-02 57 J\x94rg M\x81ller'),
                  ('SHOW 2', None), ('CHOSEN', '=2'), '!SETFIELD Birthday 1 someday', '!DELETE Ann', 'DELETE 1', ('COUNT', '=2'))

    def test_typing(self):
        self.run_('key ^N\nkey Return\nexpect name is needed\nkey Return\ntype Bell\nkey Up\ntype Joanna\nkey Tab\nkey Tab\nkey Tab\nkey Tab\ntype Work, Friends\nkey Tab\ntype never\nkey Return\nexpect not a date\nkey Return\nkey Esc\ntype 3.2.1980\nkey Return\n'
                  'expect Bell, Joanna\nexpect 3 February 1980\ntype smi\nabsent Bell, Joanna\nexpect Engineer\nkey Return\nexpect Surname\nkey Undo\nkey Esc\nexpect Bell, Joanna\nclicktext Bell, Joanna\nkey ^D\nkey Return\nabsent Bell, Joanna\nkey ^Z\nexpect Bell, Joanna\nkey ^Q\n')
        p = [q for q in self.people() if q['N'].startswith('Bell')][0]
        self.assertEqual((p['FN'], p['BDAY'], p['CATEGORIES']), ('Joanna Bell', '1980-02-03', 'Work, Friends'))

    def test_clipboard(self):
        self.run_('clicktext Smith, Ann\nkey ^C\nkey ^Q\n')
        self.assertEqual(self.get('CLIPBRD/SCRAP.TXT'), 'Ann Smith\n12 High Street\nGlasgow\nG1 1AA\nScotland\n')
        self.put('FCONTACT.VCF', '')
        self.run_('key ^V\nexpect Smith, Ann\nmenu Options|Postcode\nclicktext Smith, Ann\nexpect G1 1AA Glasgow\nmenu Options|Surname\nexpect Ann Smith\nkey ^Q\n')

    def test_others(self):                      # the birthdays for FCal, the table for FSheet
        out = self.run_('menu File|Birthdays\nexpect clipboard\nkey Return\nmenu File|Send to FSheet\nexpect clipboard\nkey Return\nkey ^Q\n')
        self.assertTrue(self.there('CLIPBRD/SCRAP.CSV'))
        self.run_('menu File|Birthdays\nidle\nkey Return\nkey ^Q\n')
        s = self.get('CLIPBRD/SCRAP.ICS', 'utf-8')
        self.assertEqual(s.count('BEGIN:VEVENT'), 2)
        self.assertIn('SUMMARY:Jörg Müller', s)
        self.assertIn('DTSTART;VALUE=DATE:19620815\nRRULE:FREQ=YEARLY', s)




if __name__ == '__main__':
    subprocess.run(['cc', '-O2', '-w', '-o', EMU, *glob.glob(SPASM + '/tests/emu/*.c'), '-lm'], check=True)
    names = [a if '.' in a else 'Tests.' + a for a in sys.argv[3:]]
    del sys.argv[1:]
    try:
        r = unittest.TextTestRunner(verbosity=1).run(unittest.defaultTestLoader.loadTestsFromNames(names or ['Tests'], sys.modules['__main__']))
    finally:
        shutil.rmtree(WORK, True)
    sys.exit(not r.wasSuccessful())
