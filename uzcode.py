#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
UZCODE 1.1 — o'zbekcha dasturlash tili
======================================
Arxitektura:  Kod -> Lexer -> Parser -> AST -> bayt-kod -> CPython virtual mashinasi
(UZCODE kodi to'g'ridan-to'g'ri Python bayt-kodiga kompilyatsiya qilinadi, shuning uchun tez ishlaydi.)

Ishlatish:
    uzcode dastur.uz            dasturni ishga tushirish
    uzcode                      interaktiv rejim (REPL)
    uzcode --python dastur.uz   kod Python'da qanday ko'rinishini ko'rsatish
"""
import ast, builtins, datetime, math, os, random, re, sys, time

VERSIYA = "1.1.0"
TP = {"type_params": []} if sys.version_info >= (3, 12) else {}


# ============================== XATOLAR ==============================
class UzcodeXato(Exception):
    def __init__(self, xabar, qator=None, fayl=None):
        super().__init__(xabar)
        self.xabar, self.qator, self.fayl = xabar, qator, fayl

    def __str__(self):
        return self.xabar


def py_nom(n):
    """O'zbekcha nom -> Python ichki nomi (Yolg'on -> Yolgʼon: apostrof harfga aylanadi)."""
    n = n.replace("'", "ʼ")
    return n + "_" if n in ("True", "False", "None", "__debug__") else n


def uz_nom(n):
    """Python ichki nomi -> o'zbekcha ko'rinish."""
    return n.replace("ʼ", "'").replace("__init__", "boshlash")


# ============================== LEXER ==============================
KALIT_SOZLAR = {
    "agar", "aksagar", "aks_holda", "toki", "takrorla", "ichida", "funksiya", "qaytar",
    "toxtat", "davom_et", "va", "yoki", "emas", "klass", "olib_kel", "urinib_kor",
    "xato_bolsa", "nihoyat", "xato_chiqar", "umumiy", "otkaz", "Rost", "Yolg'on", "Bo'sh",
}
SINONIM = {"urinib_ko'r": "urinib_kor", "xato_bo'lsa": "xato_bolsa", "o'tkaz": "otkaz",
           "to'xtat": "toxtat", "Yolgon": "Yolg'on"}
APOSTROF = "'‘’ʻʼ"
IKKILI = ("**", "//", "==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", "%=")
BIRLI = "+-*/%<>=(),:[]{}."
OCHUVCHI, YOPUVCHI = "([{", ")]}"


class Token:
    __slots__ = ("tur", "qiymat", "qator")

    def __init__(self, tur, qiymat, qator):
        self.tur, self.qiymat, self.qator = tur, qiymat, qator

    def __repr__(self):
        return f"Token({self.tur}, {self.qiymat!r}, {self.qator})"


def _matn_oqi(s, i, qator):
    """s[i] — ochuvchi tirnoq. (matn, keyingi_indeks) qaytaradi."""
    tirnoq, j, n, chiqish = s[i], i + 1, len(s), []
    while j < n and s[j] != tirnoq:
        if s[j] == "\\" and j + 1 < n:
            j += 1
            chiqish.append({"n": "\n", "t": "\t", "\\": "\\", "'": "'", '"': '"'}.get(s[j], "\\" + s[j]))
        else:
            chiqish.append(s[j])
        j += 1
    if j >= n:
        raise UzcodeXato(f"Matn yopilmagan: oxirida tirnoq ({tirnoq}) qo'yishni unutdingiz", qator)
    return "".join(chiqish), j + 1


def lexer(matn):
    tokenlar, chekinish, qavslar = [], [0], []
    qator = 0
    for qator, xom in enumerate(matn.split("\n"), 1):
        s = xom.rstrip("\r").expandtabs(4)
        if qator == 1:
            s = s.lstrip("﻿")
        if not s.strip() or s.strip().startswith("#"):
            continue
        k = len(s) - len(s.lstrip(" "))
        if not qavslar:                      # qavs ichida qator boshidagi probellar hisobga olinmaydi
            if k > chekinish[-1]:
                chekinish.append(k)
                tokenlar.append(Token("INDENT", None, qator))
            else:
                while k < chekinish[-1]:
                    chekinish.pop()
                    tokenlar.append(Token("DEDENT", None, qator))
                if k != chekinish[-1]:
                    raise UzcodeXato("Probellar soni noto'g'ri (ichkariga surish mos kelmadi)", qator)
        i, n = k, len(s)
        while i < n:
            c = s[i]
            if c == " ":
                i += 1
            elif c == "#":
                break
            elif c.isdigit():
                j = i
                while j < n and (s[j].isdigit() or s[j] == "_"):
                    j += 1
                if j < n - 1 and s[j] == "." and s[j + 1].isdigit():
                    j += 1
                    while j < n and s[j].isdigit():
                        j += 1
                    tokenlar.append(Token("SON", float(s[i:j].replace("_", "")), qator))
                else:
                    tokenlar.append(Token("SON", int(s[i:j].replace("_", "")), qator))
                i = j
            elif c in "fF" and i + 1 < n and s[i + 1] in "\"'":
                v, i = _matn_oqi(s, i + 1, qator)
                tokenlar.append(Token("FMATN", v, qator))
            elif c.isalpha() or c == "_":
                j = i
                # Yolg'on, Bo'sh: harflar orasidagi apostrof so'zning qismi
                while j < n and (s[j].isalnum() or s[j] == "_" or
                                 (s[j] in APOSTROF and j + 1 < n and s[j + 1].isalpha())):
                    j += 1
                so_z = "".join("'" if ch in APOSTROF else ch for ch in s[i:j])
                so_z = SINONIM.get(so_z, so_z)
                tokenlar.append(Token("KS" if so_z in KALIT_SOZLAR else "NOM", so_z, qator))
                i = j
            elif c in "\"'":
                v, i = _matn_oqi(s, i, qator)
                tokenlar.append(Token("MATN", v, qator))
            elif s[i:i + 2] in IKKILI:
                tokenlar.append(Token("OP", s[i:i + 2], qator))
                i += 2
            elif c in BIRLI:
                if c in OCHUVCHI:
                    qavslar.append((c, qator))
                elif c in YOPUVCHI:
                    if not qavslar:
                        raise UzcodeXato(f"Ortiqcha yopuvchi qavs: '{c}'", qator)
                    och = qavslar.pop()[0]
                    if OCHUVCHI.index(och) != YOPUVCHI.index(c):
                        raise UzcodeXato(f"'{och}' qavsi '{c}' bilan yopildi — mos emas", qator)
                tokenlar.append(Token("OP", c, qator))
                i += 1
            else:
                raise UzcodeXato(f"Noma'lum belgi: '{c}'", qator)
        if not qavslar:
            tokenlar.append(Token("YANGI", None, qator))
    if qavslar:
        x = UzcodeXato(f"'{qavslar[-1][0]}' qavsi yopilmagan", qavslar[-1][1])
        x.davomi_bor = True
        raise x
    while len(chekinish) > 1:
        chekinish.pop()
        tokenlar.append(Token("DEDENT", None, qator))
    tokenlar.append(Token("OXIR", None, qator))
    return tokenlar


# ============================== PARSER (-> AST) ==============================
OPLAR = {"+": ast.Add, "-": ast.Sub, "*": ast.Mult, "/": ast.Div,
         "//": ast.FloorDiv, "%": ast.Mod, "**": ast.Pow}
SOLISHTIR = {"==": ast.Eq, "!=": ast.NotEq, "<": ast.Lt, ">": ast.Gt, "<=": ast.LtE, ">=": ast.GtE}


def L(node, q):
    """AST tuguniga qator raqamini yozadi (xato xabarlari uchun)."""
    node.lineno = node.end_lineno = q
    node.col_offset = node.end_col_offset = 0
    return node


def N(nom, q, ctx=None):
    return L(ast.Name(id=nom, ctx=ctx or ast.Load()), q)


def C(qiymat, q):
    return L(ast.Constant(value=qiymat), q)


def CH(f, args, q, kw=None):
    return L(ast.Call(func=f, args=args, keywords=kw or []), q)


def _tavsif(tok):
    if tok.tur == "YANGI":
        return "qator oxiri"
    if tok.tur == "OXIR":
        return "fayl oxiri"
    if tok.tur in ("INDENT", "DEDENT"):
        return "ichkariga surish"
    if tok.tur == "MATN":
        return f'"{tok.qiymat}"'
    return str(tok.qiymat)


class Parser:
    def __init__(self, tokenlar):
        self.t, self.p = tokenlar, 0
        self.funk = self.sikl = 0       # nechta funksiya / sikl ichidamiz
        self.klass = None               # joriy klass nomi (ota. uchun)
        self.klass_tanasi = False       # to'g'ridan-to'g'ri klass tanasidami

    # --- yordamchilar ---
    def ko_r(self, d=0):
        return self.t[min(self.p + d, len(self.t) - 1)]

    def ol(self):
        tok = self.t[self.p]
        self.p += 1
        return tok

    def shu(self, tur, qiymat=None):
        tok = self.ko_r()
        return tok.tur == tur and (qiymat is None or tok.qiymat == qiymat)

    def kut(self, tur, qiymat=None, tavsif=None):
        if not self.shu(tur, qiymat):
            tok = self.ko_r()
            raise UzcodeXato(f"'{tavsif or qiymat or tur}' kutilgan edi, lekin '{_tavsif(tok)}' topildi", tok.qator)
        return self.ol()

    def nom(self, tavsif):
        return self.kut("NOM", None, tavsif).qiymat

    # --- buyruqlar ---
    def dastur(self):
        buyruqlar = []
        while not self.shu("OXIR"):
            buyruqlar.append(self.buyruq())
        return buyruqlar

    def blok(self):
        self.kut("OP", ":", "( : ) ikki nuqta")
        self.kut("YANGI", None, "qator oxiri")
        if not self.shu("INDENT"):
            raise UzcodeXato("Ikki nuqtadan keyin ichkariga surilgan (4 ta probel) kod kerak", self.ko_r().qator)
        self.ol()
        buyruqlar = []
        while not self.shu("DEDENT") and not self.shu("OXIR"):
            buyruqlar.append(self.buyruq())
        if self.shu("DEDENT"):
            self.ol()
        return buyruqlar

    def sikl_bloki(self):
        self.sikl += 1
        try:
            return self.blok()
        finally:
            self.sikl -= 1

    def buyruq(self):
        tok = self.ko_r()
        q = tok.qator
        if tok.tur == "INDENT":
            raise UzcodeXato("Kutilmagan ichkariga surish (ortiqcha probellar)", q)
        if tok.tur == "KS":
            usul = getattr(self, "b_" + tok.qiymat, None)
            if usul:
                self.ol()
                return L(usul(q), q)
        return self.oddiy_buyruq(q)

    def b_agar(self, q):
        bosh = oxirgi = ast.If(test=self.ifoda(), body=self.blok(), orelse=[])
        while self.shu("KS", "aksagar"):
            qq = self.ol().qator
            yangi = L(ast.If(test=self.ifoda(), body=self.blok(), orelse=[]), qq)
            oxirgi.orelse = [yangi]
            oxirgi = yangi
        if self.shu("KS", "aks_holda"):
            self.ol()
            oxirgi.orelse = self.blok()
        return bosh

    def b_toki(self, q):
        return ast.While(test=self.ifoda(), body=self.sikl_bloki(), orelse=[])

    def b_takrorla(self, q):
        nomlar = [self.nom("o'zgaruvchi nomi")]
        while self.shu("OP", ","):
            self.ol()
            nomlar.append(self.nom("o'zgaruvchi nomi"))
        if len(nomlar) == 1:
            maqsad = N(py_nom(nomlar[0]), q, ast.Store())
        else:
            maqsad = L(ast.Tuple(elts=[N(py_nom(x), q, ast.Store()) for x in nomlar], ctx=ast.Store()), q)
        self.kut("KS", "ichida")
        it = self.ifoda()
        return ast.For(target=maqsad, iter=it, body=self.sikl_bloki(), orelse=[])

    def b_funksiya(self, q):
        nom = self.nom("funksiya nomi")
        self.kut("OP", "(")
        par, std = [], []
        while not self.shu("OP", ")"):
            pn = self.nom("parametr nomi")
            if self.shu("OP", "="):
                self.ol()
                std.append(self.ifoda())
            elif std:
                raise UzcodeXato("Standart qiymatli parametrdan keyin oddiy parametr kelishi mumkin emas", q)
            par.append(pn)
            if not self.shu("OP", ")"):
                self.kut("OP", ",", "vergul (,)")
        self.kut("OP", ")")
        metod = self.klass_tanasi
        if metod:                                   # klass ichida: bu avtomatik qo'shiladi
            if "bu" in par:
                raise UzcodeXato("'bu' ni parametr sifatida yozmang — u klass ichida avtomatik bor", q)
            par = ["bu"] + par
            if nom == "boshlash":
                nom = "__init__"
        eski = (self.funk, self.sikl, self.klass_tanasi)
        self.funk, self.sikl, self.klass_tanasi = self.funk + 1, 0, False
        try:
            tana = self.blok()
        finally:
            self.funk, self.sikl, self.klass_tanasi = eski
        args = ast.arguments(posonlyargs=[], args=[L(ast.arg(arg=py_nom(p)), q) for p in par],
                             vararg=None, kwonlyargs=[], kw_defaults=[], kwarg=None, defaults=std)
        return ast.FunctionDef(name=py_nom(nom), args=args, body=tana, decorator_list=[],
                               returns=None, **TP)

    def b_klass(self, q):
        nom = self.nom("klass nomi")
        otalar = []
        if self.shu("OP", "("):
            self.ol()
            if not self.shu("OP", ")"):
                otalar.append(self.ifoda())
            self.kut("OP", ")")
        eski = (self.klass, self.klass_tanasi, self.funk, self.sikl)
        self.klass, self.klass_tanasi, self.sikl = nom, True, 0
        try:
            tana = self.blok()
        finally:
            self.klass, self.klass_tanasi, self.funk, self.sikl = eski
        return ast.ClassDef(name=py_nom(nom), bases=otalar, keywords=[], body=tana,
                            decorator_list=[], **TP)

    def b_qaytar(self, q):
        if not self.funk:
            raise UzcodeXato("'qaytar' faqat funksiya ichida ishlatiladi", q)
        qiy = None if self.shu("YANGI") else self.ifodalar()
        self.kut("YANGI", None, "qator oxiri")
        return ast.Return(value=qiy)

    def b_toxtat(self, q):
        if not self.sikl:
            raise UzcodeXato("'toxtat' faqat sikl (toki / takrorla) ichida ishlatiladi", q)
        self.kut("YANGI", None, "qator oxiri")
        return ast.Break()

    def b_davom_et(self, q):
        if not self.sikl:
            raise UzcodeXato("'davom_et' faqat sikl (toki / takrorla) ichida ishlatiladi", q)
        self.kut("YANGI", None, "qator oxiri")
        return ast.Continue()

    def b_otkaz(self, q):
        self.kut("YANGI", None, "qator oxiri")
        return ast.Pass()

    def b_umumiy(self, q):
        nomlar = [py_nom(self.nom("o'zgaruvchi nomi"))]
        while self.shu("OP", ","):
            self.ol()
            nomlar.append(py_nom(self.nom("o'zgaruvchi nomi")))
        self.kut("YANGI", None, "qator oxiri")
        return ast.Global(names=nomlar)

    def b_olib_kel(self, q):
        nomlar = [self.nom("modul nomi")]
        while self.shu("OP", ","):
            self.ol()
            nomlar.append(self.nom("modul nomi"))
        self.kut("YANGI", None, "qator oxiri")
        buyruqlar = [L(ast.Assign(targets=[N(py_nom(m), q, ast.Store())],
                                  value=CH(N("_uz_olib_kel", q), [C(m, q)], q)), q) for m in nomlar]
        return buyruqlar[0] if len(buyruqlar) == 1 else ast.If(test=C(True, q), body=buyruqlar, orelse=[])

    def b_xato_chiqar(self, q):
        qiy = self.ifoda()
        self.kut("YANGI", None, "qator oxiri")
        return ast.Raise(exc=CH(N("_uz_xato_yarat", q), [qiy], q), cause=None)

    def b_urinib_kor(self, q):
        tana = self.blok()
        ushlagichlar, oxiri = [], []
        if self.shu("KS", "xato_bolsa"):
            qq = self.ol().qator
            o_z = py_nom(self.nom("o'zgaruvchi nomi")) if self.shu("NOM") else None
            utana = self.blok()
            if o_z:   # Python xatosini o'zbekcha xatoga aylantiramiz
                utana.insert(0, L(ast.Assign(targets=[N(o_z, qq, ast.Store())],
                                             value=CH(N("_uz_xato_tarjima", qq), [N(o_z, qq)], qq)), qq))
            ushlagichlar.append(L(ast.ExceptHandler(type=N("_uz_Xatolik", qq), name=o_z, body=utana), qq))
        if self.shu("KS", "nihoyat"):
            self.ol()
            oxiri = self.blok()
        if not ushlagichlar and not oxiri:
            raise UzcodeXato("'urinib_kor' dan keyin 'xato_bolsa' yoki 'nihoyat' bo'lishi kerak", q)
        return ast.Try(body=tana, handlers=ushlagichlar, orelse=[], finalbody=oxiri)

    def b_aksagar(self, q):
        raise UzcodeXato("'aksagar' faqat 'agar' blokidan keyin keladi", q)

    def b_aks_holda(self, q):
        raise UzcodeXato("'aks_holda' faqat 'agar' blokidan keyin keladi", q)

    def b_xato_bolsa(self, q):
        raise UzcodeXato("'xato_bolsa' faqat 'urinib_kor' blokidan keyin keladi", q)

    def oddiy_buyruq(self, q):
        e = self.ifodalar()
        tok = self.ko_r()
        if tok.tur == "OP" and tok.qiymat == "=":
            maqsadlar = [self.saqla(e, q)]
            self.ol()
            qiy = self.ifodalar()
            while self.shu("OP", "="):          # a = b = 0
                self.ol()
                maqsadlar.append(self.saqla(qiy, q))
                qiy = self.ifodalar()
            self.kut("YANGI", None, "qator oxiri")
            return L(ast.Assign(targets=maqsadlar, value=qiy), q)
        if tok.tur == "OP" and tok.qiymat in ("+=", "-=", "*=", "/=", "%="):
            self.ol()
            maqsad = self.saqla(e, q)
            if isinstance(maqsad, ast.Tuple):
                raise UzcodeXato(f"'{tok.qiymat}' bilan bir nechta o'zgaruvchini o'zgartirib bo'lmaydi", q)
            qiy = self.ifoda()
            self.kut("YANGI", None, "qator oxiri")
            return L(ast.AugAssign(target=maqsad, op=OPLAR[tok.qiymat[0]](), value=qiy), q)
        self.kut("YANGI", None, "qator oxiri")
        return L(ast.Expr(value=e), q)

    def saqla(self, e, q):
        """Ifodani tayinlash maqsadiga (Store) aylantiradi."""
        if isinstance(e, ast.Name):
            return N(e.id, q, ast.Store())
        if isinstance(e, ast.Subscript):
            return L(ast.Subscript(value=e.value, slice=e.slice, ctx=ast.Store()), q)
        if hasattr(e, "_uz_attr"):
            obyekt, nom = e._uz_attr
            return L(ast.Attribute(value=obyekt, attr=nom, ctx=ast.Store()), q)
        if isinstance(e, ast.Tuple):
            return L(ast.Tuple(elts=[self.saqla(x, q) for x in e.elts], ctx=ast.Store()), q)
        raise UzcodeXato("Tenglikning chap tomonida o'zgaruvchi nomi bo'lishi kerak", q)

    # --- ifodalar (ustuvorlik: yoki < va < emas < solishtirish < + - < * / < unar < **) ---
    def ifodalar(self):
        e = self.ifoda()
        if not self.shu("OP", ","):
            return e
        el = [e]
        while self.shu("OP", ","):
            self.ol()
            el.append(self.ifoda())
        return L(ast.Tuple(elts=el, ctx=ast.Load()), e.lineno)

    def ifoda(self):
        return self.yoki()

    def yoki(self):
        chap = self.va()
        if not self.shu("KS", "yoki"):
            return chap
        q, qiymatlar = self.ko_r().qator, [chap]
        while self.shu("KS", "yoki"):
            self.ol()
            qiymatlar.append(self.va())
        return L(ast.BoolOp(op=ast.Or(), values=qiymatlar), q)

    def va(self):
        chap = self.emas()
        if not self.shu("KS", "va"):
            return chap
        q, qiymatlar = self.ko_r().qator, [chap]
        while self.shu("KS", "va"):
            self.ol()
            qiymatlar.append(self.emas())
        return L(ast.BoolOp(op=ast.And(), values=qiymatlar), q)

    def emas(self):
        if self.shu("KS", "emas"):
            q = self.ol().qator
            return L(ast.UnaryOp(op=ast.Not(), operand=self.emas()), q)
        return self.solishtir()

    def solishtir(self):
        chap = self.qosh()
        oplar, qiymatlar = [], []
        while True:
            tok = self.ko_r()
            if tok.tur == "OP" and tok.qiymat in SOLISHTIR:
                self.ol()
                oplar.append(SOLISHTIR[tok.qiymat]())
            elif tok.tur == "KS" and tok.qiymat == "ichida":
                self.ol()
                oplar.append(ast.In())
            elif tok.tur == "KS" and tok.qiymat == "emas" and self.ko_r(1).tur == "KS" and self.ko_r(1).qiymat == "ichida":
                self.ol(), self.ol()
                oplar.append(ast.NotIn())
            else:
                break
            qiymatlar.append(self.qosh())
        if not oplar:
            return chap
        return L(ast.Compare(left=chap, ops=oplar, comparators=qiymatlar), chap.lineno)

    def qosh(self):
        chap = self.ko_p()
        while self.ko_r().tur == "OP" and self.ko_r().qiymat in ("+", "-"):
            tok = self.ol()
            chap = L(ast.BinOp(left=chap, op=OPLAR[tok.qiymat](), right=self.ko_p()), tok.qator)
        return chap

    def ko_p(self):
        chap = self.unar()
        while self.ko_r().tur == "OP" and self.ko_r().qiymat in ("*", "/", "//", "%"):
            tok = self.ol()
            chap = L(ast.BinOp(left=chap, op=OPLAR[tok.qiymat](), right=self.unar()), tok.qator)
        return chap

    def unar(self):
        if self.shu("OP", "-"):
            q = self.ol().qator
            return L(ast.UnaryOp(op=ast.USub(), operand=self.unar()), q)
        return self.daraja()

    def daraja(self):
        asos = self.postfiks()
        if self.shu("OP", "**"):
            q = self.ol().qator
            return L(ast.BinOp(left=asos, op=ast.Pow(), right=self.unar()), q)
        return asos

    def postfiks(self):
        e = self.atom()
        while True:
            if self.shu("OP", "("):
                q = self.ol().qator
                args, kw = [], []
                while not self.shu("OP", ")"):
                    if self.shu("NOM") and self.ko_r(1).tur == "OP" and self.ko_r(1).qiymat == "=":
                        k = self.ol().qiymat
                        self.ol()
                        kw.append(ast.keyword(arg=py_nom(k), value=self.ifoda()))
                    else:
                        if kw:
                            raise UzcodeXato("Nomli qiymatdan (x=...) keyin oddiy qiymat berib bo'lmaydi", q)
                        args.append(self.ifoda())
                    if not self.shu("OP", ")"):
                        self.kut("OP", ",", "vergul (,) yoki yopuvchi qavs )")
                self.kut("OP", ")")
                e = CH(e, args, q, kw)
            elif self.shu("OP", "["):
                q = self.ol().qator
                bosh = None if self.shu("OP", ":") else self.ifoda()
                if self.shu("OP", ":"):           # kesish: r[1:3]
                    self.ol()
                    oxir = None if self.shu("OP", "]") else self.ifoda()
                    idx = L(ast.Slice(lower=bosh, upper=oxir, step=None), q)
                else:
                    idx = bosh
                self.kut("OP", "]")
                e = L(ast.Subscript(value=e, slice=idx, ctx=ast.Load()), q)
            elif self.shu("OP", "."):
                q = self.ol().qator
                tok = self.ko_r()
                if tok.tur not in ("NOM", "KS"):
                    raise UzcodeXato(f"Nuqtadan keyin nom kutilgan edi, lekin '{_tavsif(tok)}' topildi", q)
                self.ol()
                nom = "__init__" if tok.qiymat == "boshlash" else py_nom(tok.qiymat)
                yangi = CH(N("_uz_attr", q), [e, C(nom, q)], q)
                yangi._uz_attr = (e, nom)
                e = yangi
            else:
                return e

    def atom(self):
        tok = self.ko_r()
        q = tok.qator
        if tok.tur in ("SON", "MATN"):
            self.ol()
            return C(tok.qiymat, q)
        if tok.tur == "FMATN":
            self.ol()
            return self.fmatn(tok.qiymat, q)
        if tok.tur == "KS" and tok.qiymat in ("Rost", "Yolg'on", "Bo'sh"):
            self.ol()
            return C({"Rost": True, "Yolg'on": False, "Bo'sh": None}[tok.qiymat], q)
        if tok.tur == "NOM":
            self.ol()
            if tok.qiymat == "ota" and self.klass and self.shu("OP", "."):   # ota.boshlash(...)
                return CH(N("_uz_ota", q), [N(py_nom(self.klass), q), N("bu", q)], q)
            return N(py_nom(tok.qiymat), q)
        if self.shu("OP", "("):
            self.ol()
            if self.shu("OP", ")"):
                self.ol()
                return L(ast.Tuple(elts=[], ctx=ast.Load()), q)
            e = self.ifoda()
            if self.shu("OP", ","):
                el = [e]
                while self.shu("OP", ","):
                    self.ol()
                    if self.shu("OP", ")"):
                        break
                    el.append(self.ifoda())
                e = L(ast.Tuple(elts=el, ctx=ast.Load()), q)
            self.kut("OP", ")", "yopuvchi qavs )")
            return e
        if self.shu("OP", "["):
            self.ol()
            el = []
            while not self.shu("OP", "]"):
                el.append(self.ifoda())
                if not self.shu("OP", "]"):
                    self.kut("OP", ",", "vergul (,) yoki ]")
            self.ol()
            return L(ast.List(elts=el, ctx=ast.Load()), q)
        if self.shu("OP", "{"):
            self.ol()
            kalitlar, qiymatlar = [], []
            while not self.shu("OP", "}"):
                kalitlar.append(self.ifoda())
                self.kut("OP", ":", "ikki nuqta (kalit: qiymat)")
                qiymatlar.append(self.ifoda())
                if not self.shu("OP", "}"):
                    self.kut("OP", ",", "vergul (,) yoki }")
            self.ol()
            return L(ast.Dict(keys=kalitlar, values=qiymatlar), q)
        raise UzcodeXato(f"Bu yerda qiymat kutilgan edi, lekin '{_tavsif(tok)}' topildi", q)

    def fmatn(self, s, q):
        """f"Salom {ism}!" -> _uz_f("Salom ", ism, "!")"""
        qismlar, bufer, i = [], [], 0
        while i < len(s):
            c = s[i]
            if c in "{}" and s[i + 1:i + 2] == c:
                bufer.append(c)
                i += 2
            elif c == "{":
                j = s.find("}", i)
                if j < 0:
                    raise UzcodeXato("f-matnda '{' yopilmagan", q)
                if bufer:
                    qismlar.append(C("".join(bufer), q))
                    bufer = []
                tokenlar = lexer(s[i + 1:j].strip())
                for t in tokenlar:
                    t.qator = q
                ichki = Parser(tokenlar)
                ichki.klass = self.klass
                qismlar.append(ichki.ifoda())
                if not ichki.shu("YANGI"):
                    raise UzcodeXato("f-matndagi { } ichida bitta ifoda bo'lishi kerak", q)
                i = j + 1
            else:
                bufer.append(c)
                i += 1
        if bufer:
            qismlar.append(C("".join(bufer), q))
        return CH(N("_uz_f", q), qismlar, q)


# ============================== ISHLASH MUHITI (runtime) ==============================
PY_TURLAR = {"int": "son", "float": "kasr son", "str": "matn", "list": "ro'yxat", "dict": "lug'at",
             "bool": "mantiq", "NoneType": "Bo'sh", "tuple": "juftlik", "range": "oraliq",
             "function": "funksiya", "builtin_function_or_method": "funksiya", "method": "metod",
             "type": "klass", "Modul": "modul", "UzcodeXato": "xato", "super": "ota klass"}


def _tr(py_tur):
    return PY_TURLAR.get(py_tur, uz_nom(py_tur))


def tur_nomi(x):
    if isinstance(x, BaseException):
        return "xato"
    return _tr(type(x).__name__)


class Modul:
    def __init__(self, nom):
        self._uz_nom = nom


def korsat(x, ichki=False):
    """Qiymatni o'zbekcha matn ko'rinishiga keltiradi (chiqar() shu orqali ishlaydi)."""
    t = type(x)
    if t is str:
        return '"' + x + '"' if ichki else x
    if t is int or t is float:
        return str(x)
    if x is True:
        return "Rost"
    if x is False:
        return "Yolg'on"
    if x is None:
        return "Bo'sh"
    if t is list or t is range:
        return "[" + ", ".join(korsat(e, True) for e in x) + "]"
    if t is tuple:
        return "(" + ", ".join(korsat(e, True) for e in x) + ")"
    if t is dict:
        return "{" + ", ".join(f"{korsat(k, True)}: {korsat(v, True)}" for k, v in x.items()) + "}"
    if isinstance(x, BaseException):
        return tarjima(x).xabar
    if isinstance(x, Modul):
        return f"<modul {x._uz_nom}>"
    if isinstance(x, type):
        return f"<klass {uz_nom(x.__name__)}>"
    if callable(x) and not hasattr(type(x), "matn"):
        return f"<funksiya {uz_nom(getattr(x, '__qualname__', '?'))}>"
    if callable(getattr(type(x), "matn", None)):
        return korsat(x.matn())
    return f"<{uz_nom(t.__name__)} obyekti>"


def _f(*qismlar):
    return "".join(map(korsat, qismlar))


def _tartibla(r):
    def tartibla(teskari=False):
        r.sort(reverse=bool(teskari))
    return tartibla


def _ajrat(s):
    def ajrat(ajratuvchi=None):
        return s.split(ajratuvchi)
    return ajrat


def _birlashtir(s):
    def birlashtir(royxat):
        return s.join(korsat(x) for x in royxat)
    return birlashtir


# Ichki turlar uchun o'zbekcha metodlar: r.qosh(5), s.katta_harf(), d.kalitlar()
METODLAR = {
    list: {"qosh": lambda o: o.append, "kengaytir": lambda o: o.extend, "joyla": lambda o: o.insert,
           "olib_tashla": lambda o: o.remove, "chiqarib_ol": lambda o: o.pop, "tozala": lambda o: o.clear,
           "tartibla": _tartibla, "teskari": lambda o: o.reverse, "indeks": lambda o: o.index,
           "sana": lambda o: o.count, "nusxa": lambda o: o.copy},
    str: {"katta_harf": lambda o: o.upper, "kichik_harf": lambda o: o.lower,
          "bosh_harf": lambda o: o.capitalize, "sarlavha": lambda o: o.title, "ajrat": _ajrat,
          "birlashtir": _birlashtir, "almashtir": lambda o: o.replace, "qirq": lambda o: o.strip,
          "boshlanadimi": lambda o: o.startswith, "tugaydimi": lambda o: o.endswith,
          "top": lambda o: o.find, "sana": lambda o: o.count, "raqammi": lambda o: o.isdigit,
          "harfmi": lambda o: o.isalpha},
    dict: {"kalitlar": lambda o: lambda: list(o.keys()), "qiymatlar": lambda o: lambda: list(o.values()),
           "juftlar": lambda o: lambda: list(o.items()), "ol": lambda o: o.get,
           "olib_tashla": lambda o: o.pop, "yangila": lambda o: o.update, "tozala": lambda o: o.clear,
           "nusxa": lambda o: o.copy},
    tuple: {"indeks": lambda o: o.index, "sana": lambda o: o.count},
    int: {}, float: {}, bool: {}, type(None): {}, range: {},
}


def _attr(o, nom):
    """obyekt.nom — o'zbekcha metodlar yoki foydalanuvchi klassining xususiyatlari."""
    m = METODLAR.get(type(o))
    if m is not None:
        f = m.get(nom)
        if f is not None:
            return f(o)
        bor = ", ".join(m) or "yo'q"
        raise UzcodeXato(f"'{tur_nomi(o)}' da '{uz_nom(nom)}' degan metod yo'q (bor metodlar: {bor})")
    try:
        return getattr(o, nom)
    except AttributeError:
        if isinstance(o, Modul):
            raise UzcodeXato(f"'{o._uz_nom}' modulida '{uz_nom(nom)}' yo'q") from None
        raise UzcodeXato(f"'{tur_nomi(o)}' da '{uz_nom(nom)}' degan xususiyat yoki metod yo'q") from None


def _xato_yarat(x):
    return x if isinstance(x, BaseException) else UzcodeXato(korsat(x))


# --------------------------- Ichki funksiyalar ---------------------------
BUILTIN = {}


def _b(*nomlar):
    def dekor(f):
        f.__name__ = f.__qualname__ = py_nom(nomlar[0])
        for nom in nomlar:
            BUILTIN[py_nom(nom)] = f
        return f
    return dekor


@_b("chiqar")
def _chiqar(*qiymatlar, ajrat=" ", oxiri="\n"):
    sys.stdout.write(korsat(ajrat).join(map(korsat, qiymatlar)) + korsat(oxiri))


@_b("kirit")
def _kirit(savol=""):
    try:
        return input(korsat(savol))
    except EOFError:                 # Ctrl+D / Ctrl+Z — kiritish tugadi, dastur to'xtaydi
        print()
        raise SystemExit(0) from None


@_b("son")
def _son(x=0):
    t = type(x)
    if t is int:
        return x
    try:
        if t is float or t is bool:
            return int(x)
        if t is str:
            s = x.strip().replace(",", ".")
            try:
                return int(s)
            except ValueError:
                return int(float(s))
    except (ValueError, OverflowError):
        pass
    raise UzcodeXato(f"{korsat(x, True)} ni songa aylantirib bo'lmaydi")


@_b("kasr")
def _kasr(x=0.0):
    try:
        if type(x) is str:
            return float(x.strip().replace(",", "."))
        if isinstance(x, (int, float)):
            return float(x)
    except ValueError:
        pass
    raise UzcodeXato(f"{korsat(x, True)} ni kasr songa aylantirib bo'lmaydi")


@_b("matn")
def _matn(x=""):
    return korsat(x)


@_b("mantiq")
def _mantiq(x=False):
    return bool(x)


@_b("turi")
def _turi(x):
    return tur_nomi(x)


@_b("oraliq")
def _oraliq(*a):
    if not 1 <= len(a) <= 3 or not all(type(x) is int for x in a):
        raise UzcodeXato("oraliq() 1-3 ta butun son qabul qiladi: oraliq(5), oraliq(1, 10) yoki oraliq(0, 10, 2)")
    if len(a) == 3 and a[2] == 0:
        raise UzcodeXato("oraliq() qadami 0 bo'lishi mumkin emas")
    return range(*a)


@_b("uzunlik")
def _uzunlik(x):
    if not isinstance(x, (str, list, dict, tuple, range)):
        raise UzcodeXato(f"uzunlik() matn, ro'yxat yoki lug'at uchun ishlaydi, '{tur_nomi(x)}' uchun emas")
    return len(x)


@_b("qosh", "qo'sh")
def _qosh(r, x):
    if type(r) is not list:
        raise UzcodeXato("qosh() ning birinchi qiymati ro'yxat bo'lishi kerak")
    r.append(x)


@_b("yigindi", "yig'indi")
def _yigindi(r):
    try:
        return sum(r)
    except TypeError:
        raise UzcodeXato("yigindi() faqat sonlar ro'yxati uchun ishlaydi") from None


def _bitta_yoki_royxat(a, nom):
    r = a[0] if len(a) == 1 else a
    if not r:
        raise UzcodeXato(f"{nom}() uchun bo'sh ro'yxat berildi")
    return r


@_b("eng_katta")
def _eng_katta(*a):
    return max(_bitta_yoki_royxat(a, "eng_katta"))


@_b("eng_kichik")
def _eng_kichik(*a):
    return min(_bitta_yoki_royxat(a, "eng_kichik"))


@_b("tartiblangan")
def _tartiblangan(r, teskari=False):
    return sorted(r, reverse=bool(teskari))


@_b("teskari")
def _teskari(r):
    return r[::-1] if type(r) is str else list(r)[::-1]


@_b("yaxlitla")
def _yaxlitla(x, xona=0):
    k = 10 ** xona
    v = math.copysign(math.floor(abs(x) * k + 0.5) / k, x)
    return int(v) if xona == 0 else v


@_b("mutlaq")
def _mutlaq(x):
    return abs(x)


@_b("royxat", "ro'yxat")
def _royxat(x=()):
    return list(x)


@_b("lugat", "lug'at")
def _lugat(x=None):
    return dict(x or {})


@_b("juftla")
def _juftla(*royxatlar):
    return list(zip(*royxatlar))


@_b("raqamla")
def _raqamla(r, boshi=0):
    return list(enumerate(r, boshi))


@_b("hammasi")
def _hammasi(r):
    return all(r)


@_b("birortasi")
def _birortasi(r):
    return any(r)


@_b("belgi")
def _belgi(kod):
    return chr(kod)


@_b("belgi_kodi")
def _belgi_kodi(b):
    return ord(b)


@_b("fayl_oqi", "fayl_o'qi")
def _fayl_oqi(yol):
    with open(yol, encoding="utf-8") as f:
        return f.read()


@_b("fayl_yoz")
def _fayl_yoz(yol, matn):
    with open(yol, "w", encoding="utf-8") as f:
        f.write(korsat(matn))


@_b("fayl_qosh", "fayl_qo'sh")
def _fayl_qosh(yol, matn):
    with open(yol, "a", encoding="utf-8") as f:
        f.write(korsat(matn))


@_b("ekranni_tozala")
def _ekranni_tozala():
    os.system("cls" if os.name == "nt" else "clear")


@_b("chiqish")
def _chiqish(kod=0):
    raise SystemExit(kod)


# --------------------------- Ichki modullar (olib_kel) ---------------------------
def _modul(nom, d):
    m = Modul(nom)
    for k, v in d.items():
        setattr(m, py_nom(k), v)
    return m


def _kut(sekund):
    if not isinstance(sekund, (int, float)) or sekund < 0:
        raise UzcodeXato("kut() ga musbat son (sekund) bering")
    time.sleep(sekund)


def _veb():
    """Sahifa xotirada yasaladi va lokal serverdan beriladi (fayl yaratilmaydi)."""
    import html, http.server, webbrowser
    ichi, fon = [], []
    stil = 'body{margin:0;min-height:100vh;display:flex;align-items:center;justify-content:center;overflow:hidden;font-family:Arial,sans-serif;color:white;text-align:center;background:linear-gradient(-45deg,#0f172a,#4c1d95,#0e7490,#be185d);background-size:400% 400%;animation:fon 12s ease infinite}@keyframes fon{0%,100%{background-position:0% 50%}50%{background-position:100% 50%}}.karta{position:relative;margin:20px;padding:40px 28px;max-width:600px;border-radius:24px;background:rgba(255,255,255,.12);backdrop-filter:blur(10px)}h1{font-size:clamp(26px,6vw,44px)}button{font-size:18px;padding:12px 28px;border:0;border-radius:30px;cursor:pointer}.uchar{position:fixed;bottom:-50px;font-size:30px;pointer-events:none;animation:kotaril linear infinite}@keyframes kotaril{to{transform:translateY(-120vh) rotate(360deg)}}'

    def yozuv(gap):
        ichi.append(f"<h1>{html.escape(str(gap))}</h1>")

    def tugma(nom, javob):
        ichi.append(f'<button data-javob="{html.escape(str(javob))}" '
                    f'onclick="this.textContent=this.dataset.javob">{html.escape(str(nom))}</button>')

    def uchirish(belgilar, soni=25):
        for _ in range(soni):
            fon.append(f"<span class='uchar' style='left:{random.randint(0, 95)}%;"
                       f"animation-duration:{random.randint(6, 14)}s;animation-delay:{random.randint(0, 8)}s'>"
                       f"{html.escape(str(random.choice(belgilar)))}</span>")

    def ishga_tushir(sarlavha="UZCODE"):
        sahifa = ("<!DOCTYPE html><html lang='uz'><head><meta charset='utf-8'>"
                  "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                  f"<title>{html.escape(str(sarlavha))}</title><style>{stil}</style></head><body>"
                  + "".join(fon) + "<div class='karta'>" + "".join(ichi) + "</div></body></html>").encode("utf-8")

        class Javob(http.server.BaseHTTPRequestHandler):
            def do_GET(self):
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.end_headers()
                self.wfile.write(sahifa)

            def log_message(self, *a):
                pass

        with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Javob) as server:
            manzil = f"http://127.0.0.1:{server.server_address[1]}"
            print(f"Sayt ishlayapti: {manzil}\nTo'xtatish uchun Ctrl+C bosing.", flush=True)
            webbrowser.open(manzil)
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                print("\nSayt to'xtatildi.")

    return _modul("veb", {"yozuv": yozuv, "tugma": tugma, "uchirish": uchirish,
                          "ishga_tushir": ishga_tushir})


ICHKI_MODULLAR = {
    "veb": _veb,
    "matematika": lambda: _modul("matematika", {
        "pi": math.pi, "e": math.e, "cheksiz": math.inf, "ildiz": math.sqrt, "daraja": pow,
        "sin": math.sin, "cos": math.cos, "tan": math.tan, "log": math.log, "log10": math.log10,
        "pastga": math.floor, "yuqoriga": math.ceil, "faktorial": math.factorial, "ekub": math.gcd,
        "radian": math.radians, "gradus": math.degrees}),
    "tasodifiy": lambda: _modul("tasodifiy", {
        "son": random.randint, "kasr": random.random, "tanla": random.choice,
        "aralashtir": random.shuffle, "namuna": random.sample, "urug": random.seed}),
    "vaqt": lambda: _modul("vaqt", {
        "hozir": lambda: datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
        "sana": lambda: datetime.date.today().isoformat(),
        "soat": lambda: datetime.datetime.now().strftime("%H:%M:%S"),
        "yil": lambda: datetime.date.today().year, "oy": lambda: datetime.date.today().month,
        "kun": lambda: datetime.date.today().day, "sekund": time.time, "kut": _kut}),
    "tizim": lambda: _modul("tizim", {
        "argumentlar": lambda: list(ARGUMENTLAR), "chiqish": _chiqish,
        "os": "windows" if os.name == "nt" else sys.platform}),
}
ARGUMENTLAR = []
KESH = {}


def _olib_kel_yarat(papka):
    def olib_kel(nom):
        uz = uz_nom(nom)
        if uz in ICHKI_MODULLAR:
            if uz not in KESH:
                KESH[uz] = ICHKI_MODULLAR[uz]()
            return KESH[uz]
        yol = os.path.abspath(os.path.join(papka, uz + ".uz"))
        if yol in KESH:
            return KESH[yol]
        if not os.path.isfile(yol):
            raise UzcodeXato(f"'{uz}' moduli topilmadi. Ichki modullar: {', '.join(ICHKI_MODULLAR)}; "
                             f"yoki shu papkada '{uz}.uz' fayli bo'lishi kerak")
        m = KESH[yol] = Modul(uz)
        g = yangi_muhit(yol)
        exec(kompilyatsiya(manba_oqi(yol), yol), g)
        for k, v in g.items():          # _ bilan boshlanmagan nomlar eksport qilinadi
            if not k.startswith("_") and BUILTIN.get(k) is not v:
                setattr(m, k, v)
        return m
    return olib_kel


XAVFSIZ_BUILTINS = {"__build_class__": builtins.__build_class__}
YORDAMCHI = {"_uz_attr": _attr, "_uz_f": _f, "_uz_ota": super, "_uz_Xatolik": Exception,
             "_uz_xato_yarat": _xato_yarat}


def yangi_muhit(fayl):
    """Dastur uchun global muhit: faqat o'zbekcha nomlar (Python'ning print, open... yo'q)."""
    papka = os.path.dirname(os.path.abspath(fayl)) if fayl and not fayl.startswith("<") else os.getcwd()
    g = {"__builtins__": XAVFSIZ_BUILTINS, "__name__": "__uzcode__"}
    g.update(BUILTIN)
    g.update(YORDAMCHI)
    g["_uz_olib_kel"] = _olib_kel_yarat(papka)
    g["_uz_xato_tarjima"] = tarjima
    return g


# ============================== XATOLARNI O'ZBEKCHAGA O'GIRISH ==============================
def _tip_xatosi(s):
    m = re.search(r'can only concatenate str \(not "(\w+)"\) to str', s)
    if m:
        return (f"'+' amalini 'matn' va '{_tr(m[1])}' ustida bajarib bo'lmaydi "
                f"(maslahat: matn() bilan aylantiring yoki f\"...{{x}}\" yozing)")
    m = re.search(r"unsupported operand type\(s\) for (.+?): '(.+?)' and '(.+?)'", s)
    if m:
        op = m[1].replace(" or pow()", "")
        return (f"'{op}' amalini '{_tr(m[2])}' va '{_tr(m[3])}' ustida bajarib bo'lmaydi "
                f"(maslahat: son() yoki matn() bilan aylantiring)")
    m = re.search(r"'(.+?)' not supported between instances of '(.+?)' and '(.+?)'", s)
    if m:
        return f"'{_tr(m[2])}' va '{_tr(m[3])}' ni '{m[1]}' bilan solishtirib bo'lmaydi"
    m = re.search(r"bad operand type for unary -: '(.+?)'", s)
    if m:
        return f"Minus faqat son oldidan qo'yiladi, '{_tr(m[1])}' oldidan emas"
    m = re.search(r"can't multiply sequence by non-int of type '(.+?)'", s)
    if m:
        return f"Matn yoki ro'yxatni faqat butun songa ko'paytirish mumkin, '{_tr(m[1])}' ga emas"
    m = re.search(r"'(.+?)' object is not iterable", s)
    if m:
        return f"'{_tr(m[1])}' ustida takrorlab bo'lmaydi (ro'yxat, matn yoki oraliq() kerak)"
    m = re.search(r"'(.+?)' object is not callable", s)
    if m:
        return f"'{_tr(m[1])}' ni funksiya sifatida chaqirib bo'lmaydi"
    m = re.search(r"'(.+?)' object is not subscriptable", s)
    if m:
        return f"'{_tr(m[1])}' dan [ ] bilan element olib bo'lmaydi"
    m = re.search(r"'(.+?)' object does not support item assignment", s)
    if m:
        return f"'{_tr(m[1])}' ichidagi elementni o'zgartirib bo'lmaydi"
    if re.search(r"indices must be integers", s):
        return "Indeks butun son bo'lishi kerak"
    m = re.search(r"unhashable type: '(.+?)'", s)
    if m:
        return f"'{_tr(m[1])}' lug'at kaliti bo'la olmaydi"
    m = re.search(r"(\S+)\(\) takes (\d+) positional arguments? but (\d+) (?:was|were) given", s)
    if m:
        f, kerak, berildi = m[1], int(m[2]), int(m[3])
        if "." in f:                       # metod: 'bu' ni hisobga olmaymiz
            kerak, berildi = kerak - 1, berildi - 1
        return f"'{uz_nom(f)}' {kerak} ta qiymat kutadi, lekin {berildi} ta berildi"
    m = re.search(r"(\S+)\(\) takes from (\d+) to (\d+) positional arguments but (\d+) (?:was|were) given", s)
    if m:
        return f"'{uz_nom(m[1])}' {m[2]}-{m[3]} ta qiymat kutadi, lekin {m[4]} ta berildi"
    m = re.search(r"(\S+)\(\) missing (\d+) required positional arguments?: (.+)", s)
    if m:
        nomlar = uz_nom(m[3]).replace(" and ", ", ")
        return f"'{uz_nom(m[1])}' ga {m[2]} ta qiymat yetishmayapti: {nomlar}"
    m = re.search(r"(\S+)\(\) got an unexpected keyword argument '(.+?)'", s)
    if m:
        return f"'{uz_nom(m[1])}' da '{uz_nom(m[2])}' nomli parametr yo'q"
    m = re.search(r"must be real number, not (\w+)", s) or re.search(r"must be an? \w+.*, not '?(\w+)'?", s)
    if m:
        return f"Bu yerda son kerak edi, lekin '{_tr(m[1])}' berildi"
    return "Turlar mos kelmadi: " + s


def tarjima(x):
    """Har qanday Python xatosini o'zbekcha UzcodeXato ga aylantiradi."""
    if isinstance(x, UzcodeXato):
        return x
    s = str(x)
    nom = re.search(r"'(.+?)'", s)
    nom = uz_nom(nom[1]) if nom else "?"
    if isinstance(x, ZeroDivisionError):
        m = "Nolga bo'lib bo'lmaydi"
    elif isinstance(x, UnboundLocalError):
        m = (f"'{nom}' funksiya ichida qiymat berilishidan oldin ishlatildi. Tashqaridagi o'zgaruvchini "
             f"o'zgartirmoqchi bo'lsangiz, funksiya boshida 'umumiy {nom}' deb yozing")
    elif isinstance(x, NameError):
        m = f"'{nom}' nomli o'zgaruvchi yoki funksiya topilmadi (avval qiymat bering)"
    elif isinstance(x, RecursionError):
        m = "Funksiya o'zini juda ko'p marta chaqirdi (cheksiz rekursiya)"
    elif isinstance(x, IndexError):
        m = "Bo'sh ro'yxatdan element olib bo'lmaydi" if "empty" in s else "Indeks chegaradan tashqarida"
    elif isinstance(x, KeyError):
        m = f"{korsat(x.args[0], True) if x.args else '?'} kaliti lug'atda yo'q"
    elif isinstance(x, AttributeError):
        m = f"Bu qiymatda '{uz_nom(re.findall(chr(39) + '(.+?)' + chr(39), s)[-1]) if chr(39) in s else '?'}' degan xususiyat yo'q"
    elif isinstance(x, TypeError):
        m = _tip_xatosi(s)
    elif isinstance(x, ValueError):
        if "not in list" in s or "x not in" in s:
            m = "Bu qiymat ro'yxatda yo'q"
        elif "math domain" in s:
            m = "Matematik xato: bu qiymat uchun hisoblab bo'lmaydi (masalan, manfiy sonning ildizi)"
        elif "empty" in s:
            m = "Bo'sh ro'yxat berildi"
        elif "too many values to unpack" in s or "not enough values to unpack" in s:
            m = "O'zgaruvchilar soni qiymatlar soniga mos emas"
        else:
            m = "Noto'g'ri qiymat: " + s
    elif isinstance(x, OverflowError):
        m = "Son juda katta"
    elif isinstance(x, FileNotFoundError):
        m = f"Fayl topilmadi: {x.filename}"
    elif isinstance(x, PermissionError):
        m = f"Faylga ruxsat yo'q: {x.filename}"
    elif isinstance(x, OSError):
        m = f"Fayl bilan ishlashda xato: {x.strerror or s}"
    elif isinstance(x, MemoryError):
        m = "Kompyuter xotirasi yetmadi"
    else:
        m = f"Kutilmagan xato: {s}"
    return UzcodeXato(m)


# ============================== KOMPILYATSIYA VA ISHGA TUSHIRISH ==============================
MANBALAR = {}          # fayl -> qatorlar (xato xabarida kodni ko'rsatish uchun)
ASOSIY_FAYL = [None]


def manba_oqi(yol):
    with open(yol, "rb") as f:
        b = f.read()
    try:
        return b.decode("utf-8-sig")
    except UnicodeDecodeError:
        return b.decode("cp1251")       # eski Windows Bloknot fayllari uchun


def tahlil(matn, fayl="<uzcode>"):
    """Kod -> Python AST (ast.Module)."""
    MANBALAR[fayl] = matn.split("\n")
    try:
        daraxt = ast.Module(body=Parser(lexer(matn)).dastur(), type_ignores=[])
    except UzcodeXato as x:
        if x.fayl is None:
            x.fayl = fayl
        raise
    return ast.fix_missing_locations(daraxt)


def _kompil(daraxt, fayl, rejim):
    try:
        return compile(daraxt, fayl, rejim)
    except SyntaxError as x:
        m = x.msg
        if "global" in m:
            m = "'umumiy' funksiyaning boshida, o'zgaruvchi ishlatilishidan oldin yozilishi kerak"
        elif "duplicate argument" in m:
            m = "Funksiyada bir xil nomli parametrlar bor"
        else:
            m = "Sintaksis xatosi: " + m
        raise UzcodeXato(m, x.lineno, fayl) from None


def kompilyatsiya(matn, fayl="<uzcode>"):
    """Kod -> Python bayt-kodi."""
    return _kompil(tahlil(matn, fayl), fayl, "exec")


def ishga_tushir(matn, fayl="<uzcode>", muhit=None):
    kod = kompilyatsiya(matn, fayl)
    exec(kod, muhit if muhit is not None else yangi_muhit(fayl))


def _joy_top(x):
    """Xato yuz bergan UZCODE fayli va qatorini topadi."""
    tb, joy = x.__traceback__, None
    while tb:
        fn = tb.tb_frame.f_code.co_filename
        if fn in MANBALAR:
            joy = (fn, tb.tb_lineno)
        tb = tb.tb_next
    return joy


def xato_xabari(x):
    uz = tarjima(x)
    fayl, qator = uz.fayl, uz.qator
    if qator is None:
        joy = _joy_top(x)
        if joy:
            fayl, qator = joy
    natija = "❌ Xato"
    if qator:
        natija += f" ({qator}-qator"
        if fayl and fayl != ASOSIY_FAYL[0] and not fayl.startswith("<"):
            natija += f", {os.path.basename(fayl)}"
        natija += ")"
    natija += f": {uz.xabar}"
    satrlar = MANBALAR.get(fayl)
    if qator and satrlar and 0 < qator <= len(satrlar):
        natija += f"\n   {qator} | {satrlar[qator - 1].strip()}"
    return natija


# ============================== INTERAKTIV REJIM (REPL) ==============================
def _toliqmi(matn):
    try:
        lexer(matn)
        return True
    except UzcodeXato as x:
        return not getattr(x, "davomi_bor", False)


def repl():
    print(f"UZCODE {VERSIYA} — interaktiv rejim")
    print("Blokni tugatish: bo'sh qator  |  Chiqish: chiqish()  yoki  Ctrl+D (Windows: Ctrl+Z, Enter)")
    g = yangi_muhit(None)
    try:
        import readline  # noqa: F401  (yuqoriga strelka bilan oldingi buyruqlar)
    except ImportError:
        pass
    while True:
        try:
            satr = input("uz> ")
        except EOFError:
            print()
            return 0
        except KeyboardInterrupt:
            print()
            continue
        if not satr.strip():
            continue
        satrlar, blok = [satr], satr.split("#")[0].rstrip().endswith(":")
        while True:
            if not blok and _toliqmi("\n".join(satrlar)):
                break
            try:
                s = input("... ")
            except (EOFError, KeyboardInterrupt):
                print()
                break
            if not s.strip():
                break
            satrlar.append(s)
        matn = "\n".join(satrlar)
        try:
            daraxt = tahlil(matn, "<repl>")
            if len(daraxt.body) == 1 and isinstance(daraxt.body[0], ast.Expr):
                ifoda = ast.fix_missing_locations(ast.Expression(body=daraxt.body[0].value))
                natija = eval(_kompil(ifoda, "<repl>", "eval"), g)
                if natija is not None:
                    print(korsat(natija, True))
            else:
                exec(_kompil(daraxt, "<repl>", "exec"), g)
        except SystemExit:
            return 0
        except KeyboardInterrupt:
            print("\n⏹ To'xtatildi")
        except Exception as x:
            print(xato_xabari(x))
        sys.stdout.flush()


# ============================== BUYRUQLAR QATORI ==============================
YORDAM = f"""UZCODE {VERSIYA} — o'zbekcha dasturlash tili

Ishlatish:
  uzcode dastur.uz            dasturni ishga tushirish
  uzcode                      interaktiv rejim
  uzcode --python dastur.uz   kodning Python'dagi ko'rinishi
  uzcode --versiya            versiyani ko'rsatish
  uzcode --yordam             shu yordam"""


def _konsol_sozla():
    for oqim in (sys.stdout, sys.stderr):
        try:
            oqim.reconfigure(encoding="utf-8", errors="replace")
        except Exception:
            pass


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    _konsol_sozla()
    if not argv:
        return repl()
    if argv[0] in ("-v", "--versiya", "--version"):
        print(f"UZCODE {VERSIYA} (Python {sys.version.split()[0]})")
        return 0
    if argv[0] in ("-h", "--yordam", "--help"):
        print(YORDAM)
        return 0
    python_rejim = argv[0] == "--python"
    if python_rejim:
        argv = argv[1:]
        if not argv:
            print("Ishlatish: uzcode --python dastur.uz")
            return 1
    yol = os.path.abspath(argv[0])
    ARGUMENTLAR[:] = argv[1:]
    ASOSIY_FAYL[0] = yol
    try:
        kod = manba_oqi(yol)
    except (FileNotFoundError, IsADirectoryError):
        print(f"❌ Fayl topilmadi: {argv[0]}")
        return 1
    sys.setrecursionlimit(4000)
    try:
        if python_rejim:
            print(ast.unparse(tahlil(kod, yol)))
        else:
            ishga_tushir(kod, yol)
    except SystemExit as e:
        return e.code if isinstance(e.code, int) else 0
    except KeyboardInterrupt:
        sys.stdout.flush()
        print("\n⏹ Dastur to'xtatildi (Ctrl+C)")
        return 130
    except BrokenPipeError:
        return 0
    except Exception as x:
        sys.stdout.flush()
        print(xato_xabari(x))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
