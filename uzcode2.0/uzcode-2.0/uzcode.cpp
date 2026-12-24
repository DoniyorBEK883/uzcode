// UZCODE 2.0 — o'zbekcha dasturlash tili (C++17)
// Asl muallif: Xumoyun Xakimjonov. MIT litsenziyasi (LICENSE fayliga qarang).
#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <csignal>
#endif
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
using namespace std;
namespace fs = std::filesystem;
#define VERSIYA "2.0.0"

struct UzXato { string xabar; int qator = 0; string fayl; bool davomi = false; };
struct Chiqish { int kod; };
[[noreturn]] static void xato(const string& m) { throw UzXato{m, 0, "", false}; }

// ================= LEXER =================
struct Token { int tur; string q; int qator; };
enum { T_SON, T_MATN, T_FMATN, T_NOM, T_KS, T_OP, T_YANGI, T_IN, T_DE, T_OXIR };

static const set<string> KALIT = {"agar","aksagar","aks_holda","toki","takrorla","ichida","funksiya","qaytar",
    "toxtat","davom_et","va","yoki","emas","klass","olib_kel","urinib_kor","xato_bolsa","nihoyat",
    "xato_chiqar","umumiy","otkaz","Rost","Yolg'on","Bo'sh"};

static int apostrof(const string& s, size_t i) {       // apostrof uzunligi (baytda), yo'q bo'lsa 0
    if (i >= s.size()) return 0;
    if (s[i] == '\'') return 1;
    if (s.compare(i, 3, "\xE2\x80\x98") == 0 || s.compare(i, 3, "\xE2\x80\x99") == 0) return 3;
    if (s.compare(i, 2, "\xCA\xBB") == 0 || s.compare(i, 2, "\xCA\xBC") == 0) return 2;
    return 0;
}
static bool harf(const string& s, size_t i) {
    if (i >= s.size()) return false;
    unsigned char c = s[i];
    return isalpha(c) || c == '_' || (c >= 0x80 && !apostrof(s, i));
}

static string matn_oqi(const string& s, size_t& i, int qator) {
    char t = s[i]; size_t j = i + 1; string r;
    while (j < s.size() && s[j] != t) {
        if (s[j] == '\\' && j + 1 < s.size()) {
            char c = s[++j];
            if (c == 'n') r += '\n'; else if (c == 't') r += '\t';
            else if (c == '\\' || c == '\'' || c == '"') r += c; else { r += '\\'; r += c; }
        } else r += s[j];
        ++j;
    }
    if (j >= s.size()) throw UzXato{string("Matn yopilmagan: oxirida tirnoq (") + t + ") qo'yishni unutdingiz", qator, "", false};
    i = j + 1;
    return r;
}

static vector<Token> lexer(const string& matn) {
    vector<Token> t; vector<int> chek = {0}; vector<pair<char, int>> qavs;
    istringstream in(matn); string xom; int q = 0;
    auto bad = [&](const string& m) { throw UzXato{m, q, "", false}; };
    while (getline(in, xom)) {
        ++q;
        if (!xom.empty() && xom.back() == '\r') xom.pop_back();
        if (q == 1 && xom.rfind("\xEF\xBB\xBF", 0) == 0) xom.erase(0, 3);
        string s; for (char c : xom) { if (c == '\t') s.append(4 - s.size() % 4, ' '); else s += c; }
        size_t i = s.find_first_not_of(' ');
        if (i == string::npos || s[i] == '#') continue;
        if (qavs.empty()) {
            int k = (int)i;
            if (k > chek.back()) { chek.push_back(k); t.push_back({T_IN, "", q}); }
            else {
                while (k < chek.back()) { chek.pop_back(); t.push_back({T_DE, "", q}); }
                if (k != chek.back()) bad("Probellar soni noto'g'ri (ichkariga surish mos kelmadi)");
            }
        }
        while (i < s.size()) {
            char c = s[i]; size_t j = i;
            if (c == ' ') { ++i; continue; }
            if (c == '#') break;
            if (isdigit((unsigned char)c)) {
                auto d = [&](size_t x) { return x < s.size() && (isdigit((unsigned char)s[x]) || s[x] == '_'); };
                while (d(j)) ++j;
                if (j + 1 < s.size() && s[j] == '.' && isdigit((unsigned char)s[j + 1])) { ++j; while (d(j)) ++j; }
                string v; for (size_t x = i; x < j; ++x) if (s[x] != '_') v += s[x];
                t.push_back({T_SON, v, q}); i = j;
            } else if ((c == 'f' || c == 'F') && i + 1 < s.size() && (s[i + 1] == '"' || s[i + 1] == '\'')) {
                ++i; string v = matn_oqi(s, i, q); t.push_back({T_FMATN, v, q});
            } else if (harf(s, i)) {
                string w;
                while (j < s.size()) {
                    int a = apostrof(s, j);
                    if (a && harf(s, j + a)) { w += '\''; j += a; }
                    else if (harf(s, j) || isdigit((unsigned char)s[j])) w += s[j++];
                    else break;
                }
                if (w == "urinib_ko'r") w = "urinib_kor"; else if (w == "xato_bo'lsa") w = "xato_bolsa";
                else if (w == "o'tkaz") w = "otkaz"; else if (w == "to'xtat") w = "toxtat"; else if (w == "Yolgon") w = "Yolg'on";
                t.push_back({KALIT.count(w) ? T_KS : T_NOM, w, q}); i = j;
            } else if (c == '"' || c == '\'') {
                string v = matn_oqi(s, i, q); t.push_back({T_MATN, v, q});
            } else {
                static const set<string> IKKI = {"**","//","==","!=","<=",">=","+=","-=","*=","/=","%="};
                string two = s.substr(i, 2);
                if (IKKI.count(two)) { t.push_back({T_OP, two, q}); i += 2; continue; }
                if (!strchr("+-*/%<>=(),:[]{}.", c) || !c) bad(string("Noma'lum belgi: '") + c + "'");
                if (strchr("([{", c)) qavs.push_back({c, q});
                if (strchr(")]}", c)) {
                    if (qavs.empty()) bad(string("Ortiqcha yopuvchi qavs: '") + c + "'");
                    char o = qavs.back().first; qavs.pop_back();
                    if ((o == '(' && c != ')') || (o == '[' && c != ']') || (o == '{' && c != '}'))
                        bad(string("'") + o + "' qavsi '" + c + "' bilan yopildi — mos emas");
                }
                t.push_back({T_OP, string(1, c), q}); ++i;
            }
        }
        if (qavs.empty()) t.push_back({T_YANGI, "", q});
    }
    if (!qavs.empty()) throw UzXato{string("'") + qavs.back().first + "' qavsi yopilmagan", qavs.back().second, "", true};
    while (chek.size() > 1) { chek.pop_back(); t.push_back({T_DE, "", q}); }
    t.push_back({T_OXIR, "", q});
    return t;
}
// ================= QIYMATLAR VA AST =================
struct Obj; struct Node; struct Env; struct Value;
enum Tur { NIL, V_BOOL, V_INT, FLT, STR, LIST, TUPLE, DICT, RANGE, FUN, BUILTIN, CLS, INST, MODUL, XATO, SUPER };
struct Value {
    Tur t = NIL; long long i = 0; double f = 0; shared_ptr<Obj> o;
};
using Args = vector<Value>;
using Kw = vector<pair<string, Value>>;
using Native = function<Value(Args&, Kw&)>;
using P = shared_ptr<Node>;
struct Func {
    string nom, qnom; vector<int> par; vector<Value> std; P tana; set<int> lokal;
    shared_ptr<Env> yopiq; Obj* egasi = nullptr; int fayl = 0;
    shared_ptr<map<string, Value>> glob;
};
struct Obj {
    string s;                                   // matn / nom / xato xabari
    vector<Value> v;                            // ro'yxat, juftlik; lug'at kalitlari
    vector<Value> q;                            // lug'at qiymatlari
    unordered_map<string, size_t> idx;          // lug'at indeksi
    map<string, Value> m;                       // atributlar
    shared_ptr<Obj> ota;                        // ota klass / obyekt klassi
    shared_ptr<Func> fn; Native nat;
    Value self; bool bor_self = false;
    long long a = 0, b = 0, c = 1;              // oraliq
};
struct Env {
    vector<pair<int, Value>> v; shared_ptr<Env> ota; Func* fn = nullptr; bool klass = false;
    Value* top(int id) { for (auto& x : v) if (x.first == id) return &x.second; return nullptr; }
    void qoy(int id, const Value& x) { if (Value* p = top(id)) *p = x; else v.push_back({id, x}); }
};
static Value Int(long long x) { Value v; v.t = V_INT; v.i = x; return v; }
static Value Flt(double x) { Value v; v.t = FLT; v.f = x; return v; }
static Value Bool(bool x) { Value v; v.t = V_BOOL; v.i = x; return v; }
static Value Mk(Tur t) { Value v; v.t = t; v.o = make_shared<Obj>(); return v; }
static Value Str(const string& s) { Value v = Mk(STR); v.o->s = s; return v; }
static Value Seq(Tur t, vector<Value> a = {}) { Value v = Mk(t); v.o->v = move(a); return v; }
static Value Nat(const string& nom, Native f) { Value v = Mk(BUILTIN); v.o->s = nom; v.o->nat = move(f); return v; }

static vector<string> NOMLAR; static unordered_map<string, int> NOM_ID;
static int nid(const string& s) {
    auto a = NOM_ID.find(s); if (a != NOM_ID.end()) return a->second;
    NOMLAR.push_back(s); return NOM_ID[s] = (int)NOMLAR.size() - 1;
}
enum K { SON, MATN, FMATN, ROST, YOLGON, BOSH, NOM, ROYXAT, JUFT, LUGAT, OP, SOL, VA, YOKI, EMAS, MINUS,
         CHAQIR, KALITARG, INDEKS, KESIM, YOQ, ATR, OTA,
         BLOK, AGAR, TOKI, TAKRORLA, FUNKSIYA, KLASS, QAYTAR, TOXTAT, DAVOM, OTKAZ, UMUMIY, OLIB, CHIQAR_XATO, URINIB, TENGLA, AMAL_TENG, IFODA };
struct Node {
    K k; int q = 0; int id = -1; string s; Value val; vector<P> a;
    shared_ptr<Func> fn;                        // funksiya shabloni
};

// ================= PARSER =================
struct Parser {
    vector<Token> t; size_t p = 0; int funk = 0, sikl = 0; bool klass_tanasi = false; string klass;
    Token& kor(size_t d = 0) { return t[min(p + d, t.size() - 1)]; }
    bool shu(int tur, const string& q) { return kor().tur == tur && kor().q == q; }
    bool op(const string& q) { if (shu(T_OP, q)) { ++p; return true; } return false; }
    bool ks(const string& q) { if (shu(T_KS, q)) { ++p; return true; } return false; }
    string tavsif() {
        Token& k = kor();
        if (k.tur == T_YANGI) return "qator oxiri"; if (k.tur == T_OXIR) return "fayl oxiri";
        if (k.tur == T_IN || k.tur == T_DE) return "ichkariga surish"; return k.q;
    }
    [[noreturn]] void bad(const string& m, int q = 0) { throw UzXato{m, q ? q : kor().qator, "", false}; }
    void kut_op(const string& q, const string& tv = "") { if (!op(q)) bad("'" + (tv.empty() ? q : tv) + "' kutilgan edi, lekin '" + tavsif() + "' topildi"); }
    void yangi_q() { if (kor().tur != T_YANGI) bad("'qator oxiri' kutilgan edi, lekin '" + tavsif() + "' topildi"); ++p; }
    int nom(const string& tv) { if (kor().tur != T_NOM) bad("'" + tv + "' kutilgan edi, lekin '" + tavsif() + "' topildi"); return nid(t[p++].q); }
    P mk(K k, int q, vector<P> a = {}) { P n = make_shared<Node>(); n->k = k; n->q = q; n->a = move(a); return n; }
    P nomT(int id, int q) { P n = mk(NOM, q); n->id = id; return n; }

    P dastur() { P n = mk(BLOK, 1); while (kor().tur != T_OXIR) n->a.push_back(buyruq()); return n; }
    P blok() {
        kut_op(":", "( : ) ikki nuqta"); yangi_q();
        if (kor().tur != T_IN) bad("Ikki nuqtadan keyin ichkariga surilgan (4 ta probel) kod kerak");
        P n = mk(BLOK, kor().qator); ++p;
        while (kor().tur != T_DE && kor().tur != T_OXIR) n->a.push_back(buyruq());
        if (kor().tur == T_DE) ++p;
        return n;
    }
    P sikl_bloki() { ++sikl; P b = blok(); --sikl; return b; }
    P agar(int q) {
        P c = ifoda(), b = blok(), n = mk(AGAR, q, {c, b});
        if (kor().tur == T_KS && kor().q == "aksagar") { int qq = t[p++].qator; n->a.push_back(agar(qq)); }
        else if (ks("aks_holda")) n->a.push_back(blok());
        return n;
    }
    P buyruq() {
        Token k = kor(); int q = k.qator;
        if (k.tur == T_IN) bad("Kutilmagan ichkariga surish (ortiqcha probellar)");
        if (k.tur != T_KS) return oddiy(q);
        if (ks("agar")) return agar(q);
        if (ks("toki")) { P c = ifoda(); return mk(TOKI, q, {c, sikl_bloki()}); }
        if (ks("takrorla")) {
            P m = mk(JUFT, q); m->a.push_back(nomT(nom("o'zgaruvchi nomi"), q));
            while (op(",")) m->a.push_back(nomT(nom("o'zgaruvchi nomi"), q));
            if (!ks("ichida")) bad("'ichida' kutilgan edi, lekin '" + tavsif() + "' topildi");
            P it = ifoda(); P target = m->a.size() == 1 ? m->a[0] : m;
            return mk(TAKRORLA, q, {target, it, sikl_bloki()});
        }
        if (ks("funksiya")) return funksiya(q);
        if (ks("klass")) {
            P n = mk(KLASS, q); n->id = nom("klass nomi");
            P ota; if (op("(")) { if (!shu(T_OP, ")")) ota = ifoda(); kut_op(")"); }
            auto e1 = klass; auto e2 = klass_tanasi; int e3 = sikl;
            klass = NOMLAR[n->id]; klass_tanasi = true; sikl = 0;
            n->a.push_back(blok()); klass = e1; klass_tanasi = e2; sikl = e3;
            if (ota) n->a.push_back(ota);
            return n;
        }
        if (ks("qaytar")) {
            if (!funk) bad("'qaytar' faqat funksiya ichida ishlatiladi", q);
            P n = mk(QAYTAR, q); if (kor().tur != T_YANGI) n->a.push_back(ifodalar()); yangi_q(); return n;
        }
        if (k.q == "toxtat" || k.q == "davom_et") {
            ++p; if (!sikl) bad("'" + k.q + "' faqat sikl (toki / takrorla) ichida ishlatiladi", q);
            yangi_q(); return mk(k.q == "toxtat" ? TOXTAT : DAVOM, q);
        }
        if (ks("otkaz")) { yangi_q(); return mk(OTKAZ, q); }
        if (ks("umumiy") || ks("olib_kel")) {
            P n = mk(k.q == "umumiy" ? UMUMIY : OLIB, q);
            do n->a.push_back(nomT(nom(k.q == "umumiy" ? "o'zgaruvchi nomi" : "modul nomi"), q)); while (op(","));
            yangi_q(); return n;
        }
        if (ks("xato_chiqar")) { P n = mk(CHIQAR_XATO, q, {ifoda()}); yangi_q(); return n; }
        if (ks("urinib_kor")) {
            P n = mk(URINIB, q, {blok(), nullptr, nullptr});
            if (ks("xato_bolsa")) { if (kor().tur == T_NOM) n->id = nom("nom"); n->a[1] = blok(); }
            if (ks("nihoyat")) n->a[2] = blok();
            if (!n->a[1] && !n->a[2]) bad("'urinib_kor' dan keyin 'xato_bolsa' yoki 'nihoyat' bo'lishi kerak", q);
            return n;
        }
        if (k.q == "aksagar" || k.q == "aks_holda") bad("'" + k.q + "' faqat 'agar' blokidan keyin keladi", q);
        if (k.q == "xato_bolsa") bad("'xato_bolsa' faqat 'urinib_kor' blokidan keyin keladi", q);
        return oddiy(q);
    }
    P funksiya(int q) {
        auto fn = make_shared<Func>(); int id = nom("funksiya nomi"); fn->nom = NOMLAR[id];
        kut_op("("); P n = mk(FUNKSIYA, q); n->id = id;
        bool metod = klass_tanasi;
        if (metod) fn->par.push_back(nid("bu"));
        while (!shu(T_OP, ")")) {
            int par = nom("parametr nomi");
            if (metod && NOMLAR[par] == "bu") bad("'bu' ni parametr sifatida yozmang — u klass ichida avtomatik bor", q);
            if (find(fn->par.begin(), fn->par.end(), par) != fn->par.end()) bad("Funksiyada bir xil nomli parametrlar bor", q);
            if (op("=")) n->a.push_back(ifoda());
            else if (!n->a.empty()) bad("Standart qiymatli parametrdan keyin oddiy parametr kelishi mumkin emas", q);
            fn->par.push_back(par);
            if (!shu(T_OP, ")")) kut_op(",", "vergul (,)");
        }
        kut_op(")");
        fn->qnom = metod ? klass + "." + fn->nom : fn->nom;
        int e1 = funk, e2 = sikl; bool e3 = klass_tanasi; ++funk; sikl = 0; klass_tanasi = false;
        fn->tana = blok(); funk = e1; sikl = e2; klass_tanasi = e3;
        set<int> glob; lokallar(fn->tana, fn->lokal, glob);
        for (int x : fn->par) fn->lokal.insert(x);
        for (int x : glob) fn->lokal.erase(x);
        n->fn = fn; return n;
    }
    static void maqsad(const P& m, set<int>& s) { if (m->k == NOM) s.insert(m->id); else if (m->k == JUFT) for (auto& x : m->a) maqsad(x, s); }
    static void lokallar(const P& n, set<int>& s, set<int>& g) {
        if (!n) return;
        switch (n->k) {
            case TENGLA: for (size_t i = 0; i + 1 < n->a.size(); ++i) maqsad(n->a[i], s); return;
            case AMAL_TENG: maqsad(n->a[0], s); return;
            case TAKRORLA: maqsad(n->a[0], s); lokallar(n->a[2], s, g); return;
            case FUNKSIYA: case KLASS: s.insert(n->id); return;
            case OLIB: for (auto& x : n->a) s.insert(x->id); return;
            case UMUMIY: for (auto& x : n->a) g.insert(x->id); return;
            case URINIB: if (n->id >= 0) s.insert(n->id); break;
            case BLOK: case AGAR: case TOKI: break;
            default: return;
        }
        for (auto& x : n->a) lokallar(x, s, g);
    }
    void tekshir(const P& m, int q) {
        if (m->k == NOM || m->k == ATR || m->k == INDEKS) return;
        if (m->k == JUFT) { for (auto& x : m->a) tekshir(x, q); return; }
        bad("Tenglikning chap tomonida o'zgaruvchi nomi bo'lishi kerak", q);
    }
    P oddiy(int q) {
        P e = ifodalar();
        if (shu(T_OP, "=")) {
            P n = mk(TENGLA, q, {e});
            while (op("=")) n->a.push_back(ifodalar());
            for (size_t i = 0; i + 1 < n->a.size(); ++i) tekshir(n->a[i], q);
            yangi_q(); return n;
        }
        string o = kor().q;
        if (kor().tur == T_OP && (o == "+=" || o == "-=" || o == "*=" || o == "/=" || o == "%=")) {
            ++p; tekshir(e, q);
            if (e->k == JUFT) bad("'" + o + "' bilan bir nechta o'zgaruvchini o'zgartirib bo'lmaydi", q);
            P n = mk(AMAL_TENG, q, {e, ifoda()}); n->s = o.substr(0, 1); yangi_q(); return n;
        }
        yangi_q(); return mk(IFODA, q, {e});
    }
    P ifodalar() {
        P e = ifoda(); if (!shu(T_OP, ",")) return e;
        P n = mk(JUFT, e->q, {e});
        while (op(",")) { if (kor().tur == T_YANGI || shu(T_OP, "=")) break; n->a.push_back(ifoda()); }
        return n;
    }
    P ifoda() { return yoki(); }
    P yoki() { P a = va(); while (shu(T_KS, "yoki")) { int q = t[p++].qator; a = mk(YOKI, q, {a, va()}); } return a; }
    P va() { P a = emas(); while (shu(T_KS, "va")) { int q = t[p++].qator; a = mk(VA, q, {a, emas()}); } return a; }
    P emas() { if (shu(T_KS, "emas")) { int q = t[p++].qator; return mk(EMAS, q, {emas()}); } return solishtir(); }
    P solishtir() {
        P a = qosh(); P n = mk(SOL, a->q, {a});
        for (;;) {
            string o = kor().q;
            if (kor().tur == T_OP && (o == "==" || o == "!=" || o == "<" || o == ">" || o == "<=" || o == ">=")) ++p;
            else if (shu(T_KS, "ichida")) ++p;
            else if (shu(T_KS, "emas") && kor(1).tur == T_KS && kor(1).q == "ichida") { p += 2; o = "emas ichida"; }
            else break;
            P r = qosh(); P x = mk(OP, r->q); x->s = o; x->a = {r}; n->a.push_back(x);
        }
        return n->a.size() == 1 ? a : n;
    }
    P bin(const string& o, int q, P a, P b) { P n = mk(OP, q, {a, b}); n->s = o; return n; }
    P qosh() { P a = kop(); while (kor().tur == T_OP && (kor().q == "+" || kor().q == "-")) { Token k = t[p++]; a = bin(k.q, k.qator, a, kop()); } return a; }
    P kop() {
        P a = unar();
        while (kor().tur == T_OP && (kor().q == "*" || kor().q == "/" || kor().q == "//" || kor().q == "%")) { Token k = t[p++]; a = bin(k.q, k.qator, a, unar()); }
        return a;
    }
    P unar() {
        if (shu(T_OP, "-")) { int q = t[p++].qator; return mk(MINUS, q, {unar()}); }
        P a = postfiks();
        if (shu(T_OP, "**")) { int q = t[p++].qator; return bin("**", q, a, unar()); }
        return a;
    }
    P postfiks() {
        P e = atom();
        for (;;) {
            int q = kor().qator;
            if (op("(")) {
                P c = mk(CHAQIR, q, {e}); bool kw = false;
                while (!shu(T_OP, ")")) {
                    if (kor().tur == T_NOM && kor(1).tur == T_OP && kor(1).q == "=") {
                        P k = mk(KALITARG, q); k->s = t[p].q; p += 2; k->a = {ifoda()}; c->a.push_back(k); kw = true;
                    } else { if (kw) bad("Nomli qiymatdan (x=...) keyin oddiy qiymat berib bo'lmaydi", q); c->a.push_back(ifoda()); }
                    if (!shu(T_OP, ")")) kut_op(",", "vergul (,) yoki yopuvchi qavs )");
                }
                kut_op(")"); e = c;
            } else if (op("[")) {
                P bosh = shu(T_OP, ":") ? mk(YOQ, q) : ifoda();
                if (op(":")) { P oxir = shu(T_OP, "]") ? mk(YOQ, q) : ifoda(); e = mk(KESIM, q, {e, bosh, oxir}); }
                else e = mk(INDEKS, q, {e, bosh});
                kut_op("]");
            } else if (op(".")) {
                if (kor().tur != T_NOM && kor().tur != T_KS) bad("Nuqtadan keyin nom kutilgan edi, lekin '" + tavsif() + "' topildi", q);
                P a = mk(ATR, q, {e}); a->s = t[p++].q; e = a;
            } else return e;
        }
    }
    P atom() {
        Token k = kor(); int q = k.qator;
        if (k.tur == T_SON) {
            ++p; P n = mk(SON, q);
            try { n->val = k.q.find('.') == string::npos ? Int(stoll(k.q)) : Flt(stod(k.q)); }
            catch (const exception&) { bad("Son juda katta", q); }
            return n;
        }
        if (k.tur == T_MATN) { ++p; P n = mk(MATN, q); n->val = Str(k.q); return n; }
        if (k.tur == T_FMATN) { ++p; return fmatn(k.q, q); }
        if (ks("Rost")) return mk(ROST, q);
        if (ks("Yolg'on")) return mk(YOLGON, q);
        if (ks("Bo'sh")) return mk(BOSH, q);
        if (k.tur == T_NOM) {
            ++p;
            if (k.q == "ota" && !klass.empty() && op(".")) {      // ota.boshlash(...)
                if (kor().tur != T_NOM) bad("'ota.' dan keyin nom kerak", q);
                P a = mk(ATR, q, {mk(OTA, q)}); a->s = t[p++].q; return a;
            }
            return nomT(nid(k.q), q);
        }
        if (op("(")) {
            if (op(")")) return mk(JUFT, q);
            P e = ifoda();
            if (shu(T_OP, ",")) { P n = mk(JUFT, q, {e}); while (op(",")) { if (shu(T_OP, ")")) break; n->a.push_back(ifoda()); } e = n; }
            kut_op(")", "yopuvchi qavs )"); return e;
        }
        if (op("[")) {
            P n = mk(ROYXAT, q);
            while (!shu(T_OP, "]")) { n->a.push_back(ifoda()); if (!shu(T_OP, "]")) kut_op(",", "vergul (,) yoki ]"); }
            ++p; return n;
        }
        if (op("{")) {
            P n = mk(LUGAT, q);
            while (!shu(T_OP, "}")) {
                n->a.push_back(ifoda()); kut_op(":", "ikki nuqta (kalit: qiymat)"); n->a.push_back(ifoda());
                if (!shu(T_OP, "}")) kut_op(",", "vergul (,) yoki }");
            }
            ++p; return n;
        }
        bad("Bu yerda qiymat kutilgan edi, lekin '" + tavsif() + "' topildi", q);
    }
    P fmatn(const string& s, int q) {
        P n = mk(FMATN, q); string buf; size_t i = 0;
        auto tok = [&] { if (!buf.empty()) { P m = mk(MATN, q); m->val = Str(buf); n->a.push_back(m); buf.clear(); } };
        while (i < s.size()) {
            char c = s[i];
            if ((c == '{' || c == '}') && i + 1 < s.size() && s[i + 1] == c) { buf += c; i += 2; }
            else if (c == '{') {
                size_t j = s.find('}', i); if (j == string::npos) bad("f-matnda '{' yopilmagan", q);
                tok();
                string ich = s.substr(i + 1, j - i - 1);
                size_t a = ich.find_first_not_of(' '); ich = a == string::npos ? "" : ich.substr(a);
                Parser ip; ip.klass = klass; ip.t = lexer(ich); for (auto& x : ip.t) x.qator = q;
                n->a.push_back(ip.ifoda());
                if (ip.kor().tur != T_YANGI) bad("f-matndagi { } ichida bitta ifoda bo'lishi kerak", q);
                i = j + 1;
            } else { buf += c; ++i; }
        }
        tok(); return n;
    }
};
// ================= YORDAMCHILAR =================
static function<Value(Value, Args&, Kw&)> CHAQIRISH;
static string tur_nomi(const Value& v) {
    static const char* n[] = {"Bo'sh","mantiq","son","kasr son","matn","ro'yxat","juftlik","lug'at","oraliq","funksiya","funksiya","klass","obyekt","modul","xato","ota klass"};
    if (v.t == INST) return v.o->ota->s;
    return n[v.t];
}
static vector<string> belgilar(const string& s) {          // UTF-8 belgilarga ajratish
    vector<string> r; for (unsigned char c : s) { if ((c & 0xC0) != 0x80 || r.empty()) r.emplace_back(); r.back() += (char)c; } return r;
}
static bool rost(const Value& v) {
    switch (v.t) {
        case NIL: return false; case V_BOOL: case V_INT: return v.i != 0; case FLT: return v.f != 0;
        case STR: return !v.o->s.empty(); case LIST: case TUPLE: case DICT: return !v.o->v.empty();
        case RANGE: return v.o->c > 0 ? v.o->a < v.o->b : v.o->a > v.o->b;
        default: return true;
    }
}
static long long oraliq_uzun(const Obj& o) {
    if (o.c > 0) return o.a < o.b ? (long long)(((unsigned long long)o.b - o.a - 1) / o.c + 1) : 0;
    return o.a > o.b ? (long long)(((unsigned long long)o.a - o.b - 1) / (0ULL - o.c) + 1) : 0;
}
static bool sonmi(const Value& v) { return v.t == V_INT || v.t == FLT || v.t == V_BOOL; }
static double dd(const Value& v) { return v.t == FLT ? v.f : (double)v.i; }
static double son_kerak(const Value& v) { if (!sonmi(v)) xato("Bu yerda son kerak edi, lekin '" + tur_nomi(v) + "' berildi"); return dd(v); }
static long long butun_kerak(const Value& v) { if (v.t != V_INT && v.t != V_BOOL) xato("Bu yerda butun son kerak edi, lekin '" + tur_nomi(v) + "' berildi"); return v.i; }
static string matn_kerak(const Value& v) { if (v.t != STR) xato("Bu yerda matn kerak edi, lekin '" + tur_nomi(v) + "' berildi"); return v.o->s; }

static string kasr_matn(double x) {
    if (std::isnan(x)) return "nan"; if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
    char b[400]; double a = fabs(x);
    if (a == 0 || (a >= 1e-4 && a < 1e16)) {
        for (int p = 1; p <= 21; ++p) { snprintf(b, sizeof b, "%.*f", p, x); if (strtod(b, nullptr) == x) break; }
    } else for (int p = 1; p <= 17; ++p) { snprintf(b, sizeof b, "%.*g", p, x); if (strtod(b, nullptr) == x) break; }
    return b;
}
static Value* klassdan(Obj* k, const string& nom, Obj** egasi = nullptr) {
    for (; k; k = k->ota.get()) { auto a = k->m.find(nom); if (a != k->m.end()) { if (egasi) *egasi = k; return &a->second; } }
    return nullptr;
}
static string korsat(const Value& v, bool ichki = false, int d = 0) {
    if (d > 30) return "...";
    switch (v.t) {
        case NIL: return "Bo'sh"; case V_BOOL: return v.i ? "Rost" : "Yolg'on"; case V_INT: return to_string(v.i);
        case FLT: return kasr_matn(v.f); case STR: return ichki ? "\"" + v.o->s + "\"" : v.o->s;
        case LIST: case TUPLE: {
            string r = v.t == LIST ? "[" : "(";
            for (size_t i = 0; i < v.o->v.size(); ++i) r += (i ? ", " : "") + korsat(v.o->v[i], true, d + 1);
            return r + (v.t == LIST ? "]" : ")");
        }
        case RANGE: {
            string r = "["; long long n = oraliq_uzun(*v.o); if (n > 1000000) xato("Oraliq chiqarish uchun juda katta");
            for (long long i = 0; i < n; ++i) r += (i ? ", " : "") + to_string(v.o->a + i * v.o->c);
            return r + "]";
        }
        case DICT: {
            string r = "{"; for (size_t i = 0; i < v.o->v.size(); ++i) r += (i ? ", " : "") + korsat(v.o->v[i], true, d + 1) + ": " + korsat(v.o->q[i], true, d + 1);
            return r + "}";
        }
        case XATO: return v.o->s;
        case MODUL: return "<modul " + v.o->s + ">";
        case CLS: return "<klass " + v.o->s + ">";
        case FUN: return "<funksiya " + v.o->fn->qnom + ">";
        case BUILTIN: return "<funksiya " + v.o->s + ">";
        case INST: {
            if (Value* f = klassdan(v.o->ota.get(), "matn")) if (f->t == FUN) {
                Value m = Mk(FUN); m.o->fn = f->o->fn; m.o->self = v; m.o->bor_self = true;
                Args a; Kw k; return korsat(CHAQIRISH(m, a, k), false, d + 1);
            }
            return "<" + v.o->ota->s + " obyekti>";
        }
        default: return "<ota klass>";
    }
}
static string kalit(const Value& v) {
    switch (v.t) {
        case NIL: return "n"; case V_BOOL: case V_INT: return "i" + to_string(v.i);
        case FLT: if (v.f == floor(v.f) && fabs(v.f) < 9e18) return "i" + to_string((long long)v.f); return "f" + kasr_matn(v.f);
        case STR: return "s" + v.o->s;
        case TUPLE: { string r = "t"; for (auto& x : v.o->v) { string k = kalit(x); r += to_string(k.size()) + ":" + k; } return r; }
        case LIST: case DICT: xato("'" + tur_nomi(v) + "' lug'at kaliti bo'la olmaydi");
        default: { char b[40]; snprintf(b, sizeof b, "o%p", (void*)v.o.get()); return b; }
    }
}
static void lugat_qoy(Obj& d, const Value& k, const Value& v) {
    string s = kalit(k); auto a = d.idx.find(s);
    if (a != d.idx.end()) d.q[a->second] = v; else { d.idx[s] = d.v.size(); d.v.push_back(k); d.q.push_back(v); }
}
static void lugat_ochir(Obj& d, size_t i) {
    d.v.erase(d.v.begin() + i); d.q.erase(d.q.begin() + i); d.idx.clear();
    for (size_t j = 0; j < d.v.size(); ++j) d.idx[kalit(d.v[j])] = j;
}
static bool teng(const Value& a, const Value& b) {
    if (sonmi(a) && sonmi(b)) return (a.t != FLT && b.t != FLT) ? a.i == b.i : dd(a) == dd(b);
    if (a.t != b.t) return false;
    switch (a.t) {
        case NIL: return true; case STR: return a.o->s == b.o->s;
        case LIST: case TUPLE:
            if (a.o == b.o) return true; if (a.o->v.size() != b.o->v.size()) return false;
            for (size_t i = 0; i < a.o->v.size(); ++i) if (!teng(a.o->v[i], b.o->v[i])) return false;
            return true;
        case DICT:
            if (a.o->v.size() != b.o->v.size()) return false;
            for (size_t i = 0; i < a.o->v.size(); ++i) { auto x = b.o->idx.find(kalit(a.o->v[i])); if (x == b.o->idx.end() || !teng(a.o->q[i], b.o->q[x->second])) return false; }
            return true;
        default: return a.o == b.o;
    }
}
static bool kichik(const Value& a, const Value& b, const char* op = "<") {
    if (sonmi(a) && sonmi(b)) return (a.t != FLT && b.t != FLT) ? a.i < b.i : dd(a) < dd(b);
    if (a.t == STR && b.t == STR) return a.o->s < b.o->s;
    if (a.t == b.t && (a.t == LIST || a.t == TUPLE)) {
        auto &x = a.o->v, &y = b.o->v;
        for (size_t i = 0; i < x.size() && i < y.size(); ++i) if (!teng(x[i], y[i])) return kichik(x[i], y[i], op);
        return x.size() < y.size();
    }
    xato("'" + tur_nomi(a) + "' va '" + tur_nomi(b) + "' ni '" + op + "' bilan solishtirib bo'lmaydi");
}
template <class F> static void aylan(const Value& v, F f) {      // f false qaytarsa to'xtaydi
    if (v.t == LIST || v.t == TUPLE) { for (size_t i = 0; i < v.o->v.size(); ++i) { Value x = v.o->v[i]; if (!f(x)) return; } }
    else if (v.t == RANGE) { long long n = oraliq_uzun(*v.o); for (long long i = 0; i < n; ++i) if (!f(Int(v.o->a + i * v.o->c))) return; }
    else if (v.t == STR) { for (auto& c : belgilar(v.o->s)) if (!f(Str(c))) return; }
    else if (v.t == DICT) { auto k = v.o->v; for (auto& x : k) if (!f(x)) return; }
    else xato("'" + tur_nomi(v) + "' ustida takrorlab bo'lmaydi (ro'yxat, matn yoki oraliq() kerak)");
}
static vector<Value> vek(const Value& v) {
    if (v.t == RANGE && oraliq_uzun(*v.o) > 10000000) xato("Kompyuter xotirasi yetmadi");
    vector<Value> r; aylan(v, [&](const Value& x) { r.push_back(x); return true; }); return r;
}
static void tartibla(vector<Value>& v, bool teskari) {
    vector<Value> c = v;
    stable_sort(c.begin(), c.end(), [&](const Value& a, const Value& b) { return teskari ? kichik(b, a) : kichik(a, b); });
    v = move(c);
}
static size_t joy(const Value& i, size_t n) {
    if (i.t != V_INT && i.t != V_BOOL) xato("Indeks butun son bo'lishi kerak");
    long long k = i.i < 0 ? i.i + (long long)n : i.i;
    if (k < 0 || k >= (long long)n) xato("Indeks chegaradan tashqarida");
    return (size_t)k;
}
// Argumentlar sonini tekshirish va nomli qiymatlarni olish
static void soni(const string& f, Args& a, size_t mn, size_t mx) {
    if (a.size() < mn || a.size() > mx) xato("'" + f + "' " + to_string(mn) + (mn == mx ? "" : "-" + to_string(mx)) + " ta qiymat kutadi, lekin " + to_string(a.size()) + " ta berildi");
}
static void nomli(const string& f, Kw& kw, Args& a, const vector<pair<string, Value>>& par, size_t oldin) {
    if (kw.empty()) return;
    for (auto& k : kw) {
        size_t i = 0; while (i < par.size() && par[i].first != k.first) ++i;
        if (i == par.size()) xato("'" + f + "' da '" + k.first + "' nomli parametr yo'q");
        while (a.size() < oldin + i) a.push_back(par[a.size() - oldin].second);
        if (a.size() == oldin + i) a.push_back(k.second); else a[oldin + i] = k.second;
    }
    kw.clear();
}

// ================= MATN AMALLARI =================
static unsigned kod_ol(const string& c) {
    unsigned char x = c[0]; unsigned r = x < 0x80 ? x : x < 0xE0 ? x & 31 : x < 0xF0 ? x & 15 : x & 7;
    for (size_t i = 1; i < c.size(); ++i) r = (r << 6) | (c[i] & 63);
    return r;
}
static string kod_yoz(long long k) {
    if (k < 0 || k > 0x10FFFF) xato("Noto'g'ri belgi kodi");
    string r; unsigned c = (unsigned)k;
    if (c < 0x80) r += (char)c;
    else if (c < 0x800) { r += (char)(0xC0 | c >> 6); r += (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { r += (char)(0xE0 | c >> 12); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
    else { r += (char)(0xF0 | c >> 18); r += (char)(0x80 | (c >> 12 & 63)); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
    return r;
}
static string katta(const string& c) {
    unsigned k = kod_ol(c);
    if (k >= 'a' && k <= 'z') k -= 32; else if (k >= 0x430 && k <= 0x44F) k -= 32; else if (k >= 0x450 && k <= 0x45F) k -= 80;
    else if (k >= 0x460 && k <= 0x4FF && (k & 1)) k -= 1;
    return kod_yoz(k);
}
static string kichikh(const string& c) {
    unsigned k = kod_ol(c);
    if (k >= 'A' && k <= 'Z') k += 32; else if (k >= 0x410 && k <= 0x42F) k += 32; else if (k >= 0x400 && k <= 0x40F) k += 80;
    else if (k >= 0x460 && k <= 0x4FF && !(k & 1)) k += 1;
    return kod_yoz(k);
}
static bool harf_belgi(const string& c) { unsigned k = kod_ol(c); return (k < 128 && isalpha((int)k)) || (k >= 0x400 && k <= 0x4FF) || k == 0x2BB || k == 0x2BC; }

static Value metod(const Value& o, const string& n) {
    static const map<int, string> bor = {
        {LIST, "qosh, kengaytir, joyla, olib_tashla, chiqarib_ol, tozala, tartibla, teskari, indeks, sana, nusxa"},
        {STR, "katta_harf, kichik_harf, bosh_harf, sarlavha, ajrat, birlashtir, almashtir, qirq, boshlanadimi, tugaydimi, top, sana, raqammi, harfmi"},
        {DICT, "kalitlar, qiymatlar, juftlar, ol, olib_tashla, yangila, tozala, nusxa"}, {TUPLE, "indeks, sana"}};
    auto b = bor.find(o.t);
    string royxat = b == bor.end() ? "yo'q" : b->second;
    if ((", " + royxat + ",").find(", " + n + ",") == string::npos)
        xato("'" + tur_nomi(o) + "' da '" + n + "' degan metod yo'q (bor metodlar: " + royxat + ")");
    return Nat(n, [o, n](Args& a, Kw& kw) -> Value {
        Obj& x = *o.o;
        if (n == "tartibla") { nomli(n, kw, a, {{"teskari", Bool(false)}}, 0); soni(n, a, 0, 1); tartibla(x.v, !a.empty() && rost(a[0])); return Value(); }
        if (!kw.empty()) xato("'" + n + "' da '" + kw[0].first + "' nomli parametr yo'q");
        if (o.t == LIST || o.t == TUPLE) {
            if (n == "qosh") { soni(n, a, 1, 1); x.v.push_back(a[0]); }
            else if (n == "kengaytir") { soni(n, a, 1, 1); auto y = vek(a[0]); x.v.insert(x.v.end(), y.begin(), y.end()); }
            else if (n == "joyla") { soni(n, a, 2, 2); long long i = butun_kerak(a[0]), L = x.v.size(); if (i < 0) i += L; i = max(0LL, min(i, L)); x.v.insert(x.v.begin() + i, a[1]); }
            else if (n == "olib_tashla" || n == "indeks") {
                soni(n, a, 1, 1);
                for (size_t i = 0; i < x.v.size(); ++i) if (teng(x.v[i], a[0])) { if (n == "indeks") return Int(i); x.v.erase(x.v.begin() + i); return Value(); }
                xato("Bu qiymat ro'yxatda yo'q");
            }
            else if (n == "chiqarib_ol") { soni(n, a, 0, 1); if (x.v.empty()) xato("Bo'sh ro'yxatdan element olib bo'lmaydi"); size_t i = joy(a.empty() ? Int(-1) : a[0], x.v.size()); Value r = x.v[i]; x.v.erase(x.v.begin() + i); return r; }
            else if (n == "sana") { soni(n, a, 1, 1); long long k = 0; for (auto& e : x.v) if (teng(e, a[0])) ++k; return Int(k); }
            else { soni(n, a, 0, 0); if (n == "tozala") x.v.clear(); else if (n == "teskari") reverse(x.v.begin(), x.v.end()); else return Seq(LIST, x.v); }
            return Value();
        }
        if (o.t == DICT) {
            if (n == "ol" || n == "olib_tashla") {
                soni(n, a, 1, 2); auto i = x.idx.find(kalit(a[0]));
                if (i == x.idx.end()) { if (a.size() > 1) return a[1]; if (n == "ol") return Value(); xato(korsat(a[0], true) + " kaliti lug'atda yo'q"); }
                size_t k = i->second; Value r = x.q[k]; if (n == "olib_tashla") lugat_ochir(x, k); return r;
            }
            if (n == "yangila") { soni(n, a, 1, 1); if (a[0].t != DICT) xato("yangila() ga lug'at bering"); auto k = a[0].o->v, v = a[0].o->q; for (size_t i = 0; i < k.size(); ++i) lugat_qoy(x, k[i], v[i]); return Value(); }
            soni(n, a, 0, 0);
            if (n == "kalitlar") return Seq(LIST, x.v);
            if (n == "qiymatlar") return Seq(LIST, x.q);
            if (n == "juftlar") { Value r = Seq(LIST); for (size_t i = 0; i < x.v.size(); ++i) r.o->v.push_back(Seq(TUPLE, {x.v[i], x.q[i]})); return r; }
            if (n == "tozala") { x.v.clear(); x.q.clear(); x.idx.clear(); return Value(); }
            Value r = Mk(DICT); r.o->v = x.v; r.o->q = x.q; r.o->idx = x.idx; return r;
        }
        const string& s = x.s;
        if (n == "birlashtir") { soni(n, a, 1, 1); string r; bool b1 = true; aylan(a[0], [&](const Value& e) { if (!b1) r += s; b1 = false; r += korsat(e); return true; }); return Str(r); }
        if (n == "ajrat") {
            soni(n, a, 0, 1); Value r = Seq(LIST);
            if (a.empty() || a[0].t == NIL) { istringstream in(s); string w; while (in >> w) r.o->v.push_back(Str(w)); return r; }
            string sep = matn_kerak(a[0]); if (sep.empty()) xato("Noto'g'ri qiymat: ajratuvchi bo'sh bo'lmasin");
            size_t i = 0, j; while ((j = s.find(sep, i)) != string::npos) { r.o->v.push_back(Str(s.substr(i, j - i))); i = j + sep.size(); }
            r.o->v.push_back(Str(s.substr(i))); return r;
        }
        if (n == "almashtir") {
            soni(n, a, 2, 3); string e = matn_kerak(a[0]), y = matn_kerak(a[1]), r = s; long long k = a.size() > 2 ? butun_kerak(a[2]) : -1;
            if (e.empty()) return Str(s);
            for (size_t i = 0; k != 0 && (i = r.find(e, i)) != string::npos; --k) { r.replace(i, e.size(), y); i += y.size(); if (r.size() > 100000000) xato("Kompyuter xotirasi yetmadi"); }
            return Str(r);
        }
        if (n == "boshlanadimi") { soni(n, a, 1, 1); return Bool(s.rfind(matn_kerak(a[0]), 0) == 0); }
        if (n == "tugaydimi") { soni(n, a, 1, 1); string e = matn_kerak(a[0]); return Bool(s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0); }
        if (n == "top") { soni(n, a, 1, 1); size_t i = s.find(matn_kerak(a[0])); return Int(i == string::npos ? -1 : (long long)belgilar(s.substr(0, i)).size()); }
        if (n == "sana") { soni(n, a, 1, 1); string e = matn_kerak(a[0]); if (e.empty()) return Int(belgilar(s).size() + 1); long long k = 0; for (size_t i = 0; (i = s.find(e, i)) != string::npos; i += e.size()) ++k; return Int(k); }
        if (n == "qirq") {
            soni(n, a, 0, 1); string w = a.empty() ? " \t\r\n" : matn_kerak(a[0]); auto c = belgilar(s), u = belgilar(w);
            set<string> tw(u.begin(), u.end()); size_t i = 0, j = c.size(); while (i < j && tw.count(c[i])) ++i; while (j > i && tw.count(c[j - 1])) --j;
            string r; for (; i < j; ++i) r += c[i]; return Str(r);
        }
        soni(n, a, 0, 0); auto c = belgilar(s); string r;
        if (n == "raqammi") return Bool(!c.empty() && all_of(c.begin(), c.end(), [](const string& e) { return e.size() == 1 && isdigit((unsigned char)e[0]); }));
        if (n == "harfmi") return Bool(!c.empty() && all_of(c.begin(), c.end(), harf_belgi));
        bool oldin = false;
        for (size_t i = 0; i < c.size(); ++i) {
            bool k = n == "katta_harf" || (n == "bosh_harf" && i == 0) || (n == "sarlavha" && !oldin);
            r += k ? katta(c[i]) : kichikh(c[i]); oldin = harf_belgi(c[i]);
        }
        return Str(r);
    });
}
// ================= KONSOL VA FAYL =================
static bool qator_oqi(string& s) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE); DWORD m;
    if (GetConsoleMode(h, &m)) {
        wstring w; wchar_t c; DWORD n;
        while (ReadConsoleW(h, &c, 1, &n, nullptr) && n == 1 && c != L'\n') { if (c == 26 && w.empty()) return false; if (c != L'\r') w += c; }
        int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        s.assign(len, 0); if (len) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], len, nullptr, nullptr);
        return true;
    }
#endif
    if (!getline(cin, s)) return false;
    if (!s.empty() && s.back() == '\r') s.pop_back();
    return true;
}
static string fayl_oqi(const string& yol) {
    ifstream f(fs::u8path(yol), ios::binary); if (!f) xato("Fayl topilmadi: " + yol);
    stringstream b; b << f.rdbuf(); return b.str();
}
static void fayl_yoz(const string& yol, const string& m, bool qosh) {
    ofstream f(fs::u8path(yol), ios::binary | (qosh ? ios::app : ios::trunc));
    if (!f) xato("Faylga ruxsat yo'q: " + yol);
    f << m;
}
static mt19937_64 TASODIF{random_device{}()};
static long long tasodifiy(long long a, long long b) { if (a > b) xato("Noto'g'ri qiymat: tasodifiy oraliq bo'sh"); return uniform_int_distribution<long long>(a, b)(TASODIF); }
static vector<string> ARGUMENTLAR;

// ================= WEB SAYT =================
static string html(const string& s) {
    string r; for (char c : s) { if (c == '&') r += "&amp;"; else if (c == '<') r += "&lt;"; else if (c == '>') r += "&gt;"; else if (c == '"') r += "&quot;"; else if (c == '\'') r += "&#x27;"; else r += c; }
    return r;
}
static void server(const string& sahifa) {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); typedef SOCKET S; typedef int Len;
#else
    typedef int S; typedef socklen_t Len; signal(SIGPIPE, SIG_IGN);
#endif
    S s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in m{}; m.sin_family = AF_INET; m.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    Len n = sizeof m;
    if (bind(s, (sockaddr*)&m, sizeof m) != 0 || listen(s, 16) != 0 || getsockname(s, (sockaddr*)&m, &n) != 0) xato("Sayt serverini ishga tushirib bo'lmadi");
    string url = "http://127.0.0.1:" + to_string(ntohs(m.sin_port));
    cout << "Sayt ishlayapti: " << url << "\nTo'xtatish uchun Ctrl+C bosing." << endl;
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
    if (system(("open " + url + " >/dev/null 2>&1 &").c_str())) {}
#else
    if (system(("xdg-open " + url + " >/dev/null 2>&1 &").c_str())) {}
#endif
    string j = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\nContent-Length: " + to_string(sahifa.size()) + "\r\n\r\n" + sahifa;
    for (;;) {
        S c = accept(s, nullptr, nullptr); if (c == (S)-1) continue;
        thread([c, j] {
            char b[4096]; if (recv(c, b, sizeof b, 0) > 0) { size_t y = 0; while (y < j.size()) { int k = send(c, j.data() + y, (int)(j.size() - y), 0); if (k <= 0) break; y += k; } }
#ifdef _WIN32
            closesocket(c);
#else
            close(c);
#endif
        }).detach();
    }
}
static Value veb_modul() {
    auto ichi = make_shared<string>(), fon = make_shared<string>(); Value m = Mk(MODUL); m.o->s = "veb";
    auto f = [&](const string& n, Native g) { m.o->m[n] = Nat(n, g); };
    f("yozuv", [ichi](Args& a, Kw&) { soni("yozuv", a, 1, 1); *ichi += "<h1>" + html(korsat(a[0])) + "</h1>"; return Value(); });
    f("tugma", [ichi](Args& a, Kw&) { soni("tugma", a, 2, 2); *ichi += "<button data-javob=\"" + html(korsat(a[1])) + "\" onclick=\"this.textContent=this.dataset.javob\">" + html(korsat(a[0])) + "</button>"; return Value(); });
    f("uchirish", [fon](Args& a, Kw& kw) {
        nomli("uchirish", kw, a, {{"soni", Int(25)}}, 1); soni("uchirish", a, 1, 2); auto b = vek(a[0]); long long n = a.size() > 1 ? butun_kerak(a[1]) : 25;
        if (b.empty()) xato("Bo'sh ro'yxat berildi");
        for (long long i = 0; i < n && i < 1000; ++i)
            *fon += "<span class='uchar' style='left:" + to_string(tasodifiy(0, 95)) + "%;animation-duration:" + to_string(tasodifiy(6, 14)) + "s;animation-delay:" + to_string(tasodifiy(0, 8)) + "s'>" + html(korsat(b[tasodifiy(0, b.size() - 1)])) + "</span>";
        return Value(); });
    f("ishga_tushir", [ichi, fon](Args& a, Kw&) {
        soni("ishga_tushir", a, 0, 1);
        const string stil = "body{margin:0;min-height:100vh;display:flex;align-items:center;justify-content:center;overflow:hidden;font-family:Arial,sans-serif;color:white;text-align:center;background:linear-gradient(-45deg,#0f172a,#4c1d95,#0e7490,#be185d);background-size:400% 400%;animation:fon 12s ease infinite}@keyframes fon{0%,100%{background-position:0% 50%}50%{background-position:100% 50%}}.karta{position:relative;margin:20px;padding:40px 28px;max-width:600px;border-radius:24px;background:rgba(255,255,255,.12);backdrop-filter:blur(10px)}h1{font-size:clamp(26px,6vw,44px)}button{font-size:18px;padding:12px 28px;border:0;border-radius:30px;cursor:pointer}.uchar{position:fixed;bottom:-50px;font-size:30px;pointer-events:none;animation:kotaril linear infinite}@keyframes kotaril{to{transform:translateY(-120vh) rotate(360deg)}}";
        server("<!DOCTYPE html><html lang='uz'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width, initial-scale=1'><title>" + html(a.empty() ? "UZCODE" : korsat(a[0])) + "</title><style>" + stil + "</style></head><body>" + *fon + "<div class='karta'>" + *ichi + "</div></body></html>");
        return Value(); });
    return m;
}
// ================= INTERPRETATOR =================
enum Signal { ODDIY, QAYTDI, TOXTADI, DAVOMI };
struct Interp {
    unordered_map<int, Value> ichki; map<string, Value> modullar; vector<vector<string>> manba; vector<string> fayllar;
    Value natija; int chuqur = 0, fayl = 0; fs::path papka;
    static shared_ptr<Env> ildiz(shared_ptr<Env> e) { while (e->ota) e = e->ota; return e; }

    Value& qidir(int id, Env* e) {
        for (Env* x = e; x; x = x->ota.get()) {
            if (Value* p = x->top(id)) return *p;
            if (x->fn && x->fn->lokal.count(id))
                xato("'" + NOMLAR[id] + "' funksiya ichida qiymat berilishidan oldin ishlatildi. Tashqaridagi o'zgaruvchini o'zgartirmoqchi bo'lsangiz, funksiya boshida 'umumiy " + NOMLAR[id] + "' deb yozing");
        }
        auto b = ichki.find(id); if (b != ichki.end()) return b->second;
        xato("'" + NOMLAR[id] + "' nomli o'zgaruvchi yoki funksiya topilmadi (avval qiymat bering)");
    }
    void qoy(int id, const Value& v, const shared_ptr<Env>& e) {
        if (e->fn && !e->fn->lokal.count(id)) ildiz(e)->qoy(id, v); else e->qoy(id, v);
    }
    void tayinla(Node* m, const Value& v, const shared_ptr<Env>& e) {
        if (m->k == NOM) qoy(m->id, v, e);
        else if (m->k == JUFT) {
            if (v.t != LIST && v.t != TUPLE && v.t != STR && v.t != DICT && v.t != RANGE) xato("O'zgaruvchilar soni qiymatlar soniga mos emas");
            auto x = vek(v); if (x.size() != m->a.size()) xato("O'zgaruvchilar soni qiymatlar soniga mos emas");
            for (size_t i = 0; i < x.size(); ++i) tayinla(m->a[i].get(), x[i], e);
        } else if (m->k == ATR) {
            Value o = hisobla(m->a[0].get(), e);
            if (o.t != INST && o.t != CLS && o.t != MODUL) xato("'" + tur_nomi(o) + "' ichidagi elementni o'zgartirib bo'lmaydi");
            o.o->m[m->s] = v;
        } else {
            Value o = hisobla(m->a[0].get(), e), i = hisobla(m->a[1].get(), e);
            if (o.t == LIST) o.o->v[joy(i, o.o->v.size())] = v;
            else if (o.t == DICT) lugat_qoy(*o.o, i, v);
            else xato("'" + tur_nomi(o) + "' ichidagi elementni o'zgartirib bo'lmaydi");
        }
    }
    Value amal(const string& op, const Value& a, const Value& b) {
        char c = op[0];
        if (sonmi(a) && sonmi(b)) {
            bool butun = a.t != FLT && b.t != FLT; long long r;
            double x = dd(a), y = dd(b);
            if (op == "+") { if (!butun) return Flt(x + y); if (__builtin_add_overflow(a.i, b.i, &r)) xato("Son juda katta"); return Int(r); }
            if (op == "-") { if (!butun) return Flt(x - y); if (__builtin_sub_overflow(a.i, b.i, &r)) xato("Son juda katta"); return Int(r); }
            if (op == "*") { if (!butun) return Flt(x * y); if (__builtin_mul_overflow(a.i, b.i, &r)) xato("Son juda katta"); return Int(r); }
            if (op == "**") {
                if (x == 0 && y < 0) xato("Nolga bo'lib bo'lmaydi");
                if (butun && b.i >= 0) {
                    long long res = 1, base = a.i, n = b.i;
                    while (n) { if ((n & 1) && __builtin_mul_overflow(res, base, &res)) xato("Son juda katta"); n >>= 1; if (n && __builtin_mul_overflow(base, base, &base)) xato("Son juda katta"); }
                    return Int(res);
                }
                double z = pow(x, y); if (std::isnan(z)) xato("Matematik xato: bu qiymat uchun hisoblab bo'lmaydi"); if (std::isinf(z)) xato("Son juda katta"); return Flt(z);
            }
            if (y == 0) xato("Nolga bo'lib bo'lmaydi");
            if (op == "/") return Flt(x / y);
            if (butun) {
                if (b.i == -1) { if (op == "%") return Int(0); if (__builtin_sub_overflow(0LL, a.i, &r)) xato("Son juda katta"); return Int(r); }
                long long q = a.i / b.i, m = a.i % b.i; if (m && ((m < 0) != (b.i < 0))) { --q; m += b.i; }
                return Int(op == "%" ? m : q);
            }
            if (op == "//") return Flt(floor(x / y));
            double m = fmod(x, y); if (m && ((m < 0) != (y < 0))) m += y; return Flt(m);
        }
        if (op == "+") {
            if (a.t == STR && b.t == STR) return Str(a.o->s + b.o->s);
            if (a.t == b.t && (a.t == LIST || a.t == TUPLE)) { Value r = Seq(a.t, a.o->v); r.o->v.insert(r.o->v.end(), b.o->v.begin(), b.o->v.end()); return r; }
            if (a.t == STR) xato("'+' amalini 'matn' va '" + tur_nomi(b) + "' ustida bajarib bo'lmaydi (maslahat: matn() bilan aylantiring yoki f\"...{x}\" yozing)");
        }
        if (c == '*' && op.size() == 1) {
            const Value *s = &a, *n = &b; if (s->t == V_INT) swap(s, n);
            if ((s->t == STR || s->t == LIST || s->t == TUPLE) && (n->t == V_INT || n->t == V_BOOL)) {
                size_t len = s->t == STR ? s->o->s.size() : s->o->v.size();
                long long k = len ? max(0LL, n->i) : 0; if (len && k > (long long)(50000000 / len)) xato("Kompyuter xotirasi yetmadi");
                if (s->t == STR) { string r; for (long long i = 0; i < k; ++i) r += s->o->s; return Str(r); }
                Value r = Seq(s->t); for (long long i = 0; i < k; ++i) r.o->v.insert(r.o->v.end(), s->o->v.begin(), s->o->v.end()); return r;
            }
        }
        xato("'" + op + "' amalini '" + tur_nomi(a) + "' va '" + tur_nomi(b) + "' ustida bajarib bo'lmaydi (maslahat: son() yoki matn() bilan aylantiring)");
    }
    bool ichida(const Value& x, const Value& s) {
        if (s.t == STR) { if (x.t != STR) xato("Matn ichidan faqat matn qidiriladi"); return s.o->s.find(x.o->s) != string::npos; }
        if (s.t == DICT) return s.o->idx.count(kalit(x)) > 0;
        bool bor = false; aylan(s, [&](const Value& y) { bor = teng(x, y); return !bor; }); return bor;
    }
    Value solishtir(const string& op, const Value& a, const Value& b) {
        if (op == "==") return Bool(teng(a, b));
        if (op == "!=") return Bool(!teng(a, b));
        if (op == "ichida") return Bool(ichida(a, b));
        if (op == "emas ichida") return Bool(!ichida(a, b));
        if (op == "<") return Bool(kichik(a, b, "<"));
        if (op == ">") return Bool(kichik(b, a, ">"));
        bool q = op == "<=" ? kichik(a, b, "<=") : kichik(b, a, ">=");
        return Bool(q || teng(a, b));
    }
    static Value bogla(const Value& f, const Value& self) { Value m = Mk(FUN); m.o->fn = f.o->fn; m.o->self = self; m.o->bor_self = true; return m; }
    Value atribut(const Value& o, const string& n) {
        if (o.t == INST) {
            auto a = o.o->m.find(n); if (a != o.o->m.end()) return a->second;
            if (Value* p = klassdan(o.o->ota.get(), n)) return p->t == FUN && !p->o->bor_self ? bogla(*p, o) : *p;
        } else if (o.t == CLS) { if (Value* p = klassdan(o.o.get(), n)) return *p; }
        else if (o.t == MODUL) { auto a = o.o->m.find(n); if (a != o.o->m.end()) return a->second; xato("'" + o.o->s + "' modulida '" + n + "' yo'q"); }
        else if (o.t == SUPER) { if (Value* p = klassdan(o.o->ota.get(), n)) return p->t == FUN ? bogla(*p, o.o->self) : *p;
            if (n == "boshlash") return Nat(n, [](Args&, Kw&) { return Value(); }); }
        else return metod(o, n);
        xato("'" + tur_nomi(o) + "' da '" + n + "' degan xususiyat yoki metod yo'q");
    }
    Value chaqir(const Value& f, Args& a, Kw& kw) {
        if (f.t == BUILTIN) return f.o->nat(a, kw);
        if (f.t == CLS) {
            Value o = Mk(INST); o.o->ota = f.o;
            if (Value* init = klassdan(f.o.get(), "boshlash")) { Value m = bogla(*init, o); chaqir(m, a, kw); }
            else if (!a.empty() || !kw.empty()) xato("'" + f.o->s + "' klassi qiymat qabul qilmaydi (boshlash yo'q)");
            return o;
        }
        if (f.t != FUN) xato("'" + tur_nomi(f) + "' ni funksiya sifatida chaqirib bo'lmaydi");
        Func& fn = *f.o->fn;
        auto e = make_shared<Env>(); e->ota = fn.yopiq; e->fn = &fn;
        size_t n = fn.par.size(), s = f.o->bor_self ? 1 : 0, kerak = n - fn.std.size();
        if (a.size() + s > n)
            xato("'" + fn.qnom + "' " + to_string(n - s) + " ta qiymat kutadi, lekin " + to_string(a.size()) + " ta berildi");
        e->v.reserve(n + 4);
        if (s) e->v.push_back({fn.par[0], f.o->self});
        for (auto& x : a) e->v.push_back({fn.par[e->v.size()], x});
        for (auto& k : kw) {
            int id = nid(k.first);
            if (find(fn.par.begin(), fn.par.end(), id) == fn.par.end()) xato("'" + fn.qnom + "' da '" + k.first + "' nomli parametr yo'q");
            if (e->top(id)) xato("'" + k.first + "' ga ikki marta qiymat berildi");
            e->v.push_back({id, k.second});
        }
        for (size_t i = 0; i < n; ++i) if (!e->top(fn.par[i])) {
            if (i < kerak) {
                string yoq; int k = 0;
                for (size_t j = i; j < kerak; ++j) if (!e->top(fn.par[j])) { yoq += (k++ ? ", '" : "'") + NOMLAR[fn.par[j]] + "'"; }
                xato("'" + fn.qnom + "' ga " + to_string(k) + " ta qiymat yetishmayapti: " + yoq);
            }
            e->v.push_back({fn.par[i], fn.std[i - kerak]});
        }
        if (chuqur >= 3000) xato("Funksiya o'zini juda ko'p marta chaqirdi (cheksiz rekursiya)");
        struct G { Interp* in; int f; ~G() { --in->chuqur; in->fayl = f; } } g{this, fayl};
        ++chuqur; fayl = fn.fayl;
        Signal sg = bajar(fn.tana.get(), e);
        Value r = sg == QAYTDI ? move(natija) : Value(); natija = Value(); return r;
    }
    Value hisobla(Node* n, const shared_ptr<Env>& e) {
        switch (n->k) {
            case SON: case MATN: return n->val;
            case ROST: return Bool(true); case YOLGON: return Bool(false); case BOSH: case YOQ: return Value();
            case NOM: return qidir(n->id, e.get());
            case FMATN: { string r; for (auto& x : n->a) r += korsat(hisobla(x.get(), e)); return Str(r); }
            case ROYXAT: case JUFT: { Value r = Seq(n->k == ROYXAT ? LIST : TUPLE); r.o->v.reserve(n->a.size()); for (auto& x : n->a) r.o->v.push_back(hisobla(x.get(), e)); return r; }
            case LUGAT: { Value r = Mk(DICT); for (size_t i = 0; i + 1 < n->a.size(); i += 2) { Value k = hisobla(n->a[i].get(), e); lugat_qoy(*r.o, k, hisobla(n->a[i + 1].get(), e)); } return r; }
            case OP: { Value a = hisobla(n->a[0].get(), e), b = hisobla(n->a[1].get(), e); return amal(n->s, a, b); }
            case SOL: {
                Value a = hisobla(n->a[0].get(), e), r;
                for (size_t i = 1; i < n->a.size(); ++i) { Value b = hisobla(n->a[i]->a[0].get(), e); r = solishtir(n->a[i]->s, a, b); if (!r.i) return r; a = b; }
                return r;
            }
            case VA: { Value a = hisobla(n->a[0].get(), e); return rost(a) ? hisobla(n->a[1].get(), e) : a; }
            case YOKI: { Value a = hisobla(n->a[0].get(), e); return rost(a) ? a : hisobla(n->a[1].get(), e); }
            case EMAS: return Bool(!rost(hisobla(n->a[0].get(), e)));
            case MINUS: {
                Value a = hisobla(n->a[0].get(), e);
                if (a.t == FLT) return Flt(-a.f);
                if (a.t == V_INT || a.t == V_BOOL) return amal("-", Int(0), a);
                xato("Minus faqat son oldidan qo'yiladi, '" + tur_nomi(a) + "' oldidan emas");
            }
            case CHAQIR: {
                Value f = hisobla(n->a[0].get(), e); Args a; Kw kw; a.reserve(n->a.size() - 1);
                for (size_t i = 1; i < n->a.size(); ++i) {
                    Node* x = n->a[i].get();
                    if (x->k == KALITARG) kw.push_back({x->s, hisobla(x->a[0].get(), e)}); else a.push_back(hisobla(x, e));
                }
                return chaqir(f, a, kw);
            }
            case INDEKS: {
                Value o = hisobla(n->a[0].get(), e), i = hisobla(n->a[1].get(), e);
                if (o.t == LIST || o.t == TUPLE) return o.o->v[joy(i, o.o->v.size())];
                if (o.t == STR) { auto c = belgilar(o.o->s); return Str(c[joy(i, c.size())]); }
                if (o.t == DICT) { auto a = o.o->idx.find(kalit(i)); if (a == o.o->idx.end()) xato(korsat(i, true) + " kaliti lug'atda yo'q"); return o.o->q[a->second]; }
                if (o.t == RANGE) return Int(o.o->a + (long long)joy(i, oraliq_uzun(*o.o)) * o.o->c);
                xato("'" + tur_nomi(o) + "' dan [ ] bilan element olib bo'lmaydi");
            }
            case KESIM: {
                Value o = hisobla(n->a[0].get(), e), b = hisobla(n->a[1].get(), e), c = hisobla(n->a[2].get(), e);
                if (o.t != LIST && o.t != TUPLE && o.t != STR && o.t != RANGE) xato("'" + tur_nomi(o) + "' dan [ ] bilan element olib bo'lmaydi");
                vector<string> s; vector<Value> v; if (o.t == STR) s = belgilar(o.o->s); else v = vek(o);
                long long len = o.t == STR ? s.size() : v.size();
                auto cheg = [&](const Value& x, long long d) { if (x.t == NIL) return d; long long k = butun_kerak(x); if (k < 0) k += len; return max(0LL, min(k, len)); };
                long long i = cheg(b, 0), j = max(i, cheg(c, len));
                if (o.t == STR) { string r; for (; i < j; ++i) r += s[i]; return Str(r); }
                return Seq(o.t == TUPLE ? TUPLE : LIST, vector<Value>(v.begin() + i, v.begin() + j));
            }
            case ATR: return atribut(hisobla(n->a[0].get(), e), n->s);
            case OTA: {
                Env* x = e.get(); while (x && !(x->fn && x->fn->egasi)) x = x->ota.get();
                if (!x || !x->fn->egasi->ota) xato("Bu klassning ota klassi yo'q");
                Value r = Mk(SUPER); r.o->ota = x->fn->egasi->ota; r.o->self = qidir(nid("bu"), e.get()); return r;
            }
            default: xato("Sintaksis xatosi");
        }
    }
    Signal bajar(Node* n, const shared_ptr<Env>& e) {
        try { return bajar_(n, e); }
        catch (UzXato& x) { if (!x.qator && n->k != BLOK) { x.qator = n->q; x.fayl = fayllar[fayl]; } throw; }
        catch (const bad_alloc&) { throw UzXato{"Kompyuter xotirasi yetmadi", n->q, fayllar[fayl], false}; }
        catch (const exception& x) { throw UzXato{string("Kutilmagan xato: ") + x.what(), n->q, fayllar[fayl], false}; }
    }
    Signal bajar_(Node* n, const shared_ptr<Env>& e) {
        switch (n->k) {
            case BLOK: for (auto& x : n->a) { Signal s = bajar(x.get(), e); if (s != ODDIY) return s; } return ODDIY;
            case IFODA: hisobla(n->a[0].get(), e); return ODDIY;
            case TENGLA: { Value v = hisobla(n->a.back().get(), e); for (size_t i = 0; i + 1 < n->a.size(); ++i) tayinla(n->a[i].get(), v, e); return ODDIY; }
            case AMAL_TENG: {
                Node* m = n->a[0].get();
                auto yangi = [&](const Value& eski) {
                    Value b = hisobla(n->a[1].get(), e);
                    if (n->s == "+" && eski.t == LIST) { auto y = vek(b); eski.o->v.insert(eski.o->v.end(), y.begin(), y.end()); return eski; }
                    return amal(n->s, eski, b);
                };
                if (m->k == NOM) {
                    Value eski = (e->fn && !e->fn->lokal.count(m->id)) ? qidir(m->id, ildiz(e).get()) : qidir(m->id, e.get());
                    qoy(m->id, yangi(eski), e);
                } else if (m->k == ATR) {
                    Value o = hisobla(m->a[0].get(), e); Value eski = atribut(o, m->s); Value v = yangi(eski);
                    if (o.t != INST && o.t != CLS && o.t != MODUL) xato("'" + tur_nomi(o) + "' ichidagi elementni o'zgartirib bo'lmaydi");
                    o.o->m[m->s] = v;
                } else {
                    Value o = hisobla(m->a[0].get(), e), i = hisobla(m->a[1].get(), e);
                    if (o.t == LIST) { size_t k = joy(i, o.o->v.size()); Value v = yangi(o.o->v[k]); o.o->v[joy(i, o.o->v.size())] = v; }
                    else if (o.t == DICT) { auto a = o.o->idx.find(kalit(i)); if (a == o.o->idx.end()) xato(korsat(i, true) + " kaliti lug'atda yo'q"); Value v = yangi(o.o->q[a->second]); lugat_qoy(*o.o, i, v); }
                    else xato("'" + tur_nomi(o) + "' ichidagi elementni o'zgartirib bo'lmaydi");
                }
                return ODDIY;
            }
            case AGAR:
                if (rost(hisobla(n->a[0].get(), e))) return bajar(n->a[1].get(), e);
                return n->a.size() > 2 ? bajar(n->a[2].get(), e) : ODDIY;
            case TOKI:
                while (rost(hisobla(n->a[0].get(), e))) { Signal s = bajar(n->a[1].get(), e); if (s == TOXTADI) break; if (s == QAYTDI) return s; }
                return ODDIY;
            case TAKRORLA: {
                Value it = hisobla(n->a[1].get(), e); Signal r = ODDIY;
                aylan(it, [&](const Value& x) {
                    tayinla(n->a[0].get(), x, e);
                    Signal s = bajar(n->a[2].get(), e); if (s == QAYTDI) r = s; return s != TOXTADI && s != QAYTDI;
                });
                return r;
            }
            case FUNKSIYA: {
                auto f = make_shared<Func>(*n->fn); f->fayl = fayl; f->yopiq = e->klass ? e->ota : e;
                for (auto& x : n->a) f->std.push_back(hisobla(x.get(), e));
                Value v = Mk(FUN); v.o->fn = f; qoy(n->id, v, e); return ODDIY;
            }
            case KLASS: {
                Value c = Mk(CLS); c.o->s = NOMLAR[n->id];
                if (n->a.size() > 1) { Value o = hisobla(n->a[1].get(), e); if (o.t != CLS) xato("Ota faqat klass bo'lishi mumkin"); c.o->ota = o.o; }
                auto k = make_shared<Env>(); k->ota = e; k->klass = true;
                bajar(n->a[0].get(), k);
                for (auto& x : k->v) { if (x.second.t == FUN) x.second.o->fn->egasi = c.o.get(); c.o->m[NOMLAR[x.first]] = x.second; }
                qoy(n->id, c, e); return ODDIY;
            }
            case QAYTAR: natija = n->a.empty() ? Value() : hisobla(n->a[0].get(), e); return QAYTDI;
            case TOXTAT: return TOXTADI;
            case DAVOM: return DAVOMI;
            case OTKAZ: case UMUMIY: return ODDIY;
            case OLIB: for (auto& x : n->a) qoy(x->id, olib_kel(NOMLAR[x->id]), e); return ODDIY;
            case CHIQAR_XATO: xato(korsat(hisobla(n->a[0].get(), e)));
            case URINIB: {
                Signal r = ODDIY;
                auto oxiri = [&]() -> Signal { if (!n->a[2]) return ODDIY; Value saqla = natija; Signal s = bajar(n->a[2].get(), e); if (s == ODDIY) natija = saqla; return s; };
                try {
                    try { r = bajar(n->a[0].get(), e); }
                    catch (UzXato& x) {
                        if (!n->a[1]) throw;
                        if (n->id >= 0) { Value v = Mk(XATO); v.o->s = x.xabar; qoy(n->id, v, e); }
                        r = bajar(n->a[1].get(), e);
                    }
                } catch (...) { Signal s = oxiri(); if (s != ODDIY) return s; throw; }
                Signal s = oxiri(); return s != ODDIY ? s : r;
            }
            default: hisobla(n, e); return ODDIY;
        }
    }
    P tahlil(const string& kod, int f) {
        manba[f].clear(); istringstream in(kod); string s; while (getline(in, s)) manba[f].push_back(s);
        try { Parser p; p.t = lexer(kod); return p.dastur(); }
        catch (UzXato& x) { x.fayl = fayllar[f]; throw; }
    }
    int fayl_qosh_royxat(const string& nom) { fayllar.push_back(nom); manba.emplace_back(); return (int)fayllar.size() - 1; }
    Value olib_kel(const string& n);
    void ichki_funksiyalar();
    string xabar(const UzXato& x) {
        string r = "❌ Xato";
        if (x.qator) { r += " (" + to_string(x.qator) + "-qator"; if (x.fayl != fayllar[0] && x.fayl[0] != '<') r += ", " + fs::u8path(x.fayl).filename().u8string(); r += ")"; }
        r += ": " + x.xabar;
        for (size_t i = 0; i < fayllar.size(); ++i) if (fayllar[i] == x.fayl && x.qator > 0 && x.qator <= (int)manba[i].size()) {
            string s = manba[i][x.qator - 1]; size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t\r");
            if (a != string::npos) r += "\n   " + to_string(x.qator) + " | " + s.substr(a, b - a + 1);
            break;
        }
        return r;
    }
};
Value Interp::olib_kel(const string& n) {
    auto bor = modullar.find(n); if (bor != modullar.end()) return bor->second;
    Value m = Mk(MODUL); m.o->s = n;
    auto f = [&](const string& nom, size_t mn, size_t mx, function<Value(Args&)> g) {
        m.o->m[nom] = Nat(nom, [nom, mn, mx, g](Args& a, Kw& kw) { if (!kw.empty()) xato("'" + nom + "' da '" + kw[0].first + "' nomli parametr yo'q"); soni(nom, a, mn, mx); return g(a); });
    };
    auto tekshir = [](double v) { if (std::isnan(v)) xato("Matematik xato: bu qiymat uchun hisoblab bo'lmaydi (masalan, manfiy sonning ildizi)"); return Flt(v); };
    if (n == "veb") m = veb_modul();
    else if (n == "matematika") {
        const double PI = acos(-1.0);
        m.o->m["pi"] = Flt(PI); m.o->m["e"] = Flt(exp(1.0)); m.o->m["cheksiz"] = Flt(INFINITY);
        auto bir = [&](const string& nom, function<double(double)> g) { f(nom, 1, 1, [g, tekshir](Args& a) { return tekshir(g(son_kerak(a[0]))); }); };
        bir("ildiz", [](double x) { return sqrt(x); }); bir("sin", [](double x) { return sin(x); }); bir("cos", [](double x) { return cos(x); });
        bir("tan", [](double x) { return tan(x); }); bir("log10", [](double x) { return x > 0 ? log10(x) : NAN; });
        bir("radian", [PI](double x) { return x * PI / 180; }); bir("gradus", [PI](double x) { return x * 180 / PI; });
        f("log", 1, 2, [tekshir](Args& a) { double x = son_kerak(a[0]); double r = x > 0 ? log(x) : NAN; if (a.size() > 1) { double b = son_kerak(a[1]); r = b > 0 && b != 1 ? r / log(b) : NAN; } return tekshir(r); });
        f("daraja", 2, 2, [this](Args& a) { return amal("**", a[0], a[1]); });
        auto butunla = [](double v) { if (!(fabs(v) < 9e18)) xato("Son juda katta"); return Int((long long)v); };
        f("pastga", 1, 1, [butunla](Args& a) { return a[0].t == V_INT ? a[0] : butunla(floor(son_kerak(a[0]))); });
        f("yuqoriga", 1, 1, [butunla](Args& a) { return a[0].t == V_INT ? a[0] : butunla(ceil(son_kerak(a[0]))); });
        f("faktorial", 1, 1, [](Args& a) { long long k = butun_kerak(a[0]); if (k < 0) xato("Noto'g'ri qiymat: manfiy sonning faktoriali yo'q"); if (k > 20) xato("Son juda katta"); long long r = 1; while (k > 1) r *= k--; return Int(r); });
        f("ekub", 2, 2, [](Args& a) { long long x = llabs(butun_kerak(a[0])), y = llabs(butun_kerak(a[1])); while (y) { long long t = x % y; x = y; y = t; } return Int(x); });
    } else if (n == "tasodifiy") {
        f("son", 2, 2, [](Args& a) { return Int(tasodifiy(butun_kerak(a[0]), butun_kerak(a[1]))); });
        f("kasr", 0, 0, [](Args&) { return Flt(uniform_real_distribution<double>(0, 1)(TASODIF)); });
        f("tanla", 1, 1, [](Args& a) { auto v = vek(a[0]); if (v.empty()) xato("Bo'sh ro'yxatdan element olib bo'lmaydi"); return v[tasodifiy(0, v.size() - 1)]; });
        f("aralashtir", 1, 1, [](Args& a) { if (a[0].t != LIST) xato("aralashtir() ga ro'yxat bering"); shuffle(a[0].o->v.begin(), a[0].o->v.end(), TASODIF); return Value(); });
        f("namuna", 2, 2, [](Args& a) { auto v = vek(a[0]); long long k = butun_kerak(a[1]); if (k < 0 || k > (long long)v.size()) xato("Noto'g'ri qiymat: namuna soni ro'yxatdan katta"); shuffle(v.begin(), v.end(), TASODIF); v.resize(k); return Seq(LIST, v); });
        f("urug", 1, 1, [](Args& a) { TASODIF.seed(hash<string>{}(kalit(a[0]))); return Value(); });
    } else if (n == "vaqt") {
        auto vaqt = [](const char* fm) { time_t t = time(nullptr); char b[64]; strftime(b, sizeof b, fm, localtime(&t)); return string(b); };
        f("hozir", 0, 0, [vaqt](Args&) { return Str(vaqt("%Y-%m-%d %H:%M:%S")); });
        f("sana", 0, 0, [vaqt](Args&) { return Str(vaqt("%Y-%m-%d")); });
        f("soat", 0, 0, [vaqt](Args&) { return Str(vaqt("%H:%M:%S")); });
        f("yil", 0, 0, [vaqt](Args&) { return Int(stoi(vaqt("%Y"))); });
        f("oy", 0, 0, [vaqt](Args&) { return Int(stoi(vaqt("%m"))); });
        f("kun", 0, 0, [vaqt](Args&) { return Int(stoi(vaqt("%d"))); });
        f("sekund", 0, 0, [](Args&) { return Flt(chrono::duration<double>(chrono::system_clock::now().time_since_epoch()).count()); });
        f("kut", 1, 1, [](Args& a) { if (!sonmi(a[0]) || dd(a[0]) < 0) xato("kut() ga musbat son (sekund) bering"); cout.flush(); this_thread::sleep_for(chrono::duration<double>(dd(a[0]))); return Value(); });
    } else if (n == "tizim") {
        f("argumentlar", 0, 0, [](Args&) { Value r = Seq(LIST); for (auto& s : ARGUMENTLAR) r.o->v.push_back(Str(s)); return r; });
        f("chiqish", 0, 1, [](Args& a) -> Value { throw Chiqish{a.empty() ? 0 : (int)butun_kerak(a[0])}; });
#ifdef _WIN32
        m.o->m["os"] = Str("windows");
#elif defined(__APPLE__)
        m.o->m["os"] = Str("darwin");
#else
        m.o->m["os"] = Str("linux");
#endif
    } else {
        fs::path yol = papka / fs::u8path(n + ".uz");
        if (!fs::is_regular_file(yol)) xato("'" + n + "' moduli topilmadi. Ichki modullar: veb, matematika, tasodifiy, vaqt, tizim; yoki shu papkada '" + n + ".uz' fayli bo'lishi kerak");
        modullar[n] = m;
        int yangi = fayl_qosh_royxat(yol.u8string()), eski = fayl;
        try {
            P d = tahlil(fayl_oqi(yol.u8string()), yangi);
            auto g = make_shared<Env>(); fayl = yangi; bajar(d.get(), g); fayl = eski;
            for (auto& x : g->v) if (NOMLAR[x.first][0] != '_') m.o->m[NOMLAR[x.first]] = x.second;
        } catch (...) { fayl = eski; modullar.erase(n); throw; }
    }
    return modullar[n] = m;
}

void Interp::ichki_funksiyalar() {
    auto f = [&](const string& nom, size_t mn, size_t mx, function<Value(Args&)> g, vector<pair<string, Value>> par = {}, size_t oldin = 0) {
        Value v = Nat(nom, [=](Args& a, Kw& kw) { nomli(nom, kw, a, par, oldin); if (!kw.empty()) xato("'" + nom + "' da '" + kw[0].first + "' nomli parametr yo'q"); soni(nom, a, mn, mx); return g(a); });
        ichki[nid(nom)] = v;
    };
    auto boshqa = [&](const string& yangi, const string& eski) { ichki[nid(yangi)] = ichki[nid(eski)]; };
    ichki[nid("chiqar")] = Nat("chiqar", [](Args& a, Kw& kw) {
        string aj = " ", ox = "\n";
        for (auto& k : kw) { if (k.first == "ajrat") aj = korsat(k.second); else if (k.first == "oxiri") ox = korsat(k.second); else xato("'chiqar' da '" + k.first + "' nomli parametr yo'q"); }
        string r; for (size_t i = 0; i < a.size(); ++i) { if (i) r += aj; r += korsat(a[i]); }
        cout << r << ox; return Value(); });
    f("kirit", 0, 1, [](Args& a) { if (!a.empty()) cout << korsat(a[0]); cout.flush(); string s; if (!qator_oqi(s)) { cout << endl; throw Chiqish{0}; } return Str(s); });
    auto matndan = [](string s) { size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n"); s = a == string::npos ? "" : s.substr(a, b - a + 1); for (char& c : s) if (c == ',') c = '.'; return s; };
    f("son", 0, 1, [matndan](Args& a) {
        if (a.empty()) return Int(0); Value& x = a[0];
        if (x.t == V_INT) return x; if (x.t == V_BOOL) return Int(x.i);
        double d = NAN;
        if (x.t == FLT) d = x.f;
        else if (x.t == STR) {
            string s = matndan(x.o->s);
            if (!s.empty() && s.find_first_not_of("+-0123456789.eE_") == string::npos) {
                char* end; errno = 0; long long k = strtoll(s.c_str(), &end, 10);
                if (*end == 0 && end != s.c_str()) { if (errno) xato("Son juda katta"); return Int(k); }
                d = strtod(s.c_str(), &end); if (*end || end == s.c_str()) d = NAN;
            }
        }
        if (!(fabs(d) < 9.2e18)) xato(korsat(x, true) + " ni songa aylantirib bo'lmaydi");
        return Int((long long)d); });
    f("kasr", 0, 1, [matndan](Args& a) {
        if (a.empty()) return Flt(0); if (sonmi(a[0])) return Flt(dd(a[0]));
        if (a[0].t == STR) { string s = matndan(a[0].o->s); char* end; double d = strtod(s.c_str(), &end); if (!s.empty() && !*end) return Flt(d); }
        xato(korsat(a[0], true) + " ni kasr songa aylantirib bo'lmaydi"); });
    f("matn", 0, 1, [](Args& a) { return Str(a.empty() ? "" : korsat(a[0])); });
    f("mantiq", 0, 1, [](Args& a) { return Bool(!a.empty() && rost(a[0])); });
    f("turi", 1, 1, [](Args& a) { return Str(tur_nomi(a[0])); });
    f("oraliq", 1, 3, [](Args& a) {
        for (auto& x : a) if (x.t != V_INT) xato("oraliq() 1-3 ta butun son qabul qiladi: oraliq(5), oraliq(1, 10) yoki oraliq(0, 10, 2)");
        Value r = Mk(RANGE); r.o->a = a.size() > 1 ? a[0].i : 0; r.o->b = a.size() > 1 ? a[1].i : a[0].i; r.o->c = a.size() > 2 ? a[2].i : 1;
        if (!r.o->c) xato("oraliq() qadami 0 bo'lishi mumkin emas"); return r; });
    f("uzunlik", 1, 1, [](Args& a) {
        Value& x = a[0];
        if (x.t == STR) return Int(belgilar(x.o->s).size()); if (x.t == LIST || x.t == TUPLE || x.t == DICT) return Int(x.o->v.size()); if (x.t == RANGE) return Int(oraliq_uzun(*x.o));
        xato("uzunlik() matn, ro'yxat yoki lug'at uchun ishlaydi, '" + tur_nomi(x) + "' uchun emas"); });
    f("qosh", 2, 2, [](Args& a) { if (a[0].t != LIST) xato("qosh() ning birinchi qiymati ro'yxat bo'lishi kerak"); a[0].o->v.push_back(a[1]); return Value(); });
    boshqa("qo'sh", "qosh");
    f("yigindi", 1, 1, [this](Args& a) { Value s = Int(0); aylan(a[0], [&](const Value& x) { if (!sonmi(x)) xato("yigindi() faqat sonlar ro'yxati uchun ishlaydi"); s = amal("+", s, x); return true; }); return s; });
    boshqa("yig'indi", "yigindi");
    for (bool kat : {true, false}) {
        string nom = kat ? "eng_katta" : "eng_kichik";
        f(nom, 1, 1000000, [kat, nom](Args& a) {
            auto v = a.size() == 1 ? vek(a[0]) : a; if (v.empty()) xato(nom + "() uchun bo'sh ro'yxat berildi");
            Value r = v[0]; for (auto& x : v) if (kat ? kichik(r, x, ">") : kichik(x, r)) r = x; return r; });
    }
    f("tartiblangan", 1, 2, [](Args& a) { auto v = vek(a[0]); tartibla(v, a.size() > 1 && rost(a[1])); return Seq(LIST, v); }, {{"teskari", Bool(false)}}, 1);
    f("teskari", 1, 1, [](Args& a) { if (a[0].t == STR) { auto c = belgilar(a[0].o->s); string r; for (auto i = c.rbegin(); i != c.rend(); ++i) r += *i; return Str(r); } auto v = vek(a[0]); reverse(v.begin(), v.end()); return Seq(LIST, v); });
    f("yaxlitla", 1, 2, [](Args& a) {
        double x = son_kerak(a[0]); long long n = a.size() > 1 ? butun_kerak(a[1]) : 0; double k = pow(10.0, (double)n);
        double v = copysign(floor(fabs(x) * k + 0.5) / k, x);
        if (n == 0) { if (!(fabs(v) < 9.2e18)) xato("Son juda katta"); return Int((long long)v); }
        return Flt(v); }, {{"xona", Int(0)}}, 1);
    f("mutlaq", 1, 1, [this](Args& a) { if (a[0].t == FLT) return Flt(fabs(a[0].f)); son_kerak(a[0]); return a[0].i < 0 ? amal("-", Int(0), a[0]) : Int(a[0].i); });
    f("royxat", 0, 1, [](Args& a) { return Seq(LIST, a.empty() ? vector<Value>() : vek(a[0])); });
    boshqa("ro'yxat", "royxat");
    f("lugat", 0, 1, [](Args& a) {
        Value r = Mk(DICT); if (a.empty() || !rost(a[0])) return r;
        if (a[0].t == DICT) { r.o->v = a[0].o->v; r.o->q = a[0].o->q; r.o->idx = a[0].o->idx; return r; }
        for (auto& x : vek(a[0])) { auto j = vek(x); if (j.size() != 2) xato("lugat() ga juftliklar ro'yxati bering"); lugat_qoy(*r.o, j[0], j[1]); }
        return r; });
    boshqa("lug'at", "lugat");
    f("juftla", 0, 100, [](Args& a) {
        vector<vector<Value>> v; for (auto& x : a) v.push_back(vek(x)); Value r = Seq(LIST); if (v.empty()) return r;
        size_t n = v[0].size(); for (auto& x : v) n = min(n, x.size());
        for (size_t i = 0; i < n; ++i) { Value j = Seq(TUPLE); for (auto& x : v) j.o->v.push_back(x[i]); r.o->v.push_back(j); }
        return r; });
    f("raqamla", 1, 2, [](Args& a) { long long k = a.size() > 1 ? butun_kerak(a[1]) : 0; Value r = Seq(LIST); for (auto& x : vek(a[0])) r.o->v.push_back(Seq(TUPLE, {Int(k++), x})); return r; }, {{"boshi", Int(0)}}, 1);
    f("hammasi", 1, 1, [](Args& a) { bool r = true; aylan(a[0], [&](const Value& x) { r = rost(x); return r; }); return Bool(r); });
    f("birortasi", 1, 1, [](Args& a) { bool r = false; aylan(a[0], [&](const Value& x) { r = rost(x); return !r; }); return Bool(r); });
    f("belgi", 1, 1, [](Args& a) { return Str(kod_yoz(butun_kerak(a[0]))); });
    f("belgi_kodi", 1, 1, [](Args& a) { string s = matn_kerak(a[0]); if (belgilar(s).size() != 1) xato("belgi_kodi() ga bitta belgi bering"); return Int(kod_ol(s)); });
    f("fayl_oqi", 1, 1, [](Args& a) { string s = fayl_oqi(matn_kerak(a[0])); if (s.rfind("\xEF\xBB\xBF", 0) == 0) s.erase(0, 3); return Str(s); });
    boshqa("fayl_o'qi", "fayl_oqi");
    f("fayl_yoz", 2, 2, [](Args& a) { fayl_yoz(matn_kerak(a[0]), korsat(a[1]), false); return Value(); });
    f("fayl_qosh", 2, 2, [](Args& a) { fayl_yoz(matn_kerak(a[0]), korsat(a[1]), true); return Value(); });
    boshqa("fayl_qo'sh", "fayl_qosh");
    f("ekranni_tozala", 0, 0, [](Args&) { cout.flush();
#ifdef _WIN32
        if (system("cls")) {}
#else
        if (system("clear")) {}
#endif
        return Value(); });
    f("chiqish", 0, 1, [](Args& a) -> Value { throw Chiqish{a.empty() || a[0].t != V_INT ? 0 : (int)a[0].i}; });
}

// ================= INTERAKTIV REJIM VA BUYRUQLAR =================
static int repl(Interp& in) {
    cout << "UZCODE " VERSIYA " — interaktiv rejim\nBlokni tugatish: bo'sh qator  |  Chiqish: chiqish()  yoki  Ctrl+D (Windows: Ctrl+Z, Enter)\n";
    in.fayl_qosh_royxat("<repl>"); in.papka = fs::current_path();
    auto g = make_shared<Env>(); vector<P> saqla;
    for (;;) {
        cout << "uz> " << flush; string satr; if (!qator_oqi(satr)) { cout << endl; return 0; }
        if (satr.find_first_not_of(" \t") == string::npos) continue;
        string matn = satr; string k = satr.substr(0, satr.find('#')); size_t z = k.find_last_not_of(" \t"); bool blok = z != string::npos && k[z] == ':';
        for (;;) {
            if (!blok) { try { lexer(matn); break; } catch (const UzXato& x) { if (!x.davomi) break; } }
            cout << "... " << flush; string s; if (!qator_oqi(s) || s.find_first_not_of(" \t") == string::npos) break;
            matn += "\n" + s;
        }
        try {
            P d = in.tahlil(matn, 0); saqla.push_back(d);
            if (d->a.size() == 1 && d->a[0]->k == IFODA) {
                try { Value v = in.hisobla(d->a[0]->a[0].get(), g); if (v.t != NIL) cout << korsat(v, true) << endl; }
                catch (UzXato& x) { if (!x.qator) { x.qator = 1; x.fayl = "<repl>"; } throw; }
            } else in.bajar(d.get(), g);
        } catch (const UzXato& x) { cout << in.xabar(x) << endl; }
        catch (const Chiqish&) { return 0; }
        cout.flush();
    }
}

static const char* YORDAM = "UZCODE " VERSIYA " — o'zbekcha dasturlash tili\n\nIshlatish:\n  uzcode dastur.uz            dasturni ishga tushirish\n  uzcode                      interaktiv rejim\n  uzcode --versiya            versiyani ko'rsatish\n  uzcode --yordam             shu yordam\n";

int main(int argc, char** argv) {
    vector<string> arg(argv + 1, argv + argc);
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); SetConsoleCP(CP_UTF8);
    int wn = 0; wchar_t** wa = CommandLineToArgvW(GetCommandLineW(), &wn);
    if (wa) { arg.clear(); for (int i = 1; i < wn; ++i) arg.push_back(fs::path(wa[i]).u8string()); LocalFree(wa); }
#endif
    static Interp in; in.ichki_funksiyalar();
    CHAQIRISH = [](Value f, Args& a, Kw& k) { return in.chaqir(f, a, k); };
    if (arg.empty()) return repl(in);
    if (arg[0] == "-v" || arg[0] == "--versiya" || arg[0] == "--version") { cout << "UZCODE " VERSIYA " (C++)\n"; return 0; }
    if (arg[0] == "-h" || arg[0] == "--yordam" || arg[0] == "--help") { cout << YORDAM; return 0; }
    if (arg[0] == "--python") { cout << "--python 2.0 da yo'q: UZCODE endi Python ishlatmaydi.\n"; return 1; }
    ARGUMENTLAR.assign(arg.begin() + 1, arg.end());
    fs::path yol = fs::absolute(fs::u8path(arg[0]));
    if (!fs::is_regular_file(yol)) { cout << "❌ Fayl topilmadi: " << arg[0] << endl; return 1; }
    in.papka = yol.parent_path();
    in.fayl_qosh_royxat(yol.u8string());
    try {
        P d = in.tahlil(fayl_oqi(yol.u8string()), 0);
        auto g = make_shared<Env>();
        in.bajar(d.get(), g);
        cout.flush();
    } catch (const UzXato& x) { cout.flush(); cout << in.xabar(x) << endl; return 1; }
    catch (const Chiqish& c) { cout.flush(); return c.kod; }
    return 0;
}
