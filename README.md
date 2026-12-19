# UZCODE 1.1 — o'zbekcha dasturlash tili

UZCODE — kalit so'zlari, funksiyalari va xato xabarlari to'liq o'zbek tilida bo'lgan dasturlash tili.
Kod Python bayt-kodiga kompilyatsiya qilinadi, shuning uchun tez ishlaydi (v0.1 dan ~16 marta tezroq).

```
Kod (.uz) -> Lexer -> Parser -> AST -> bayt-kod -> CPython virtual mashinasi
```

## O'rnatish

Kerak: **Python 3.9+** (python.org dan; o'rnatishda "Add python.exe to PATH" ni belgilang).

**Windows:** papkadagi `ornatish.bat` ni ikki marta bosing. U:
1. `uzcode` buyrug'ini hamma joyda ishlaydigan qiladi (PATH ga qo'shadi);
2. `.uz` fayllarni ikki marta bosib ishga tushiriladigan qiladi;
3. VS Code bo'lsa — UZCODE kodini ranglash kengaytmasini o'rnatadi.

**Linux / macOS:** `sh ornatish.sh`

**pip orqali (istalgan tizim):** papka ichida `pip install .`

Tekshirish — yangi terminal oching:
```
uzcode --versiya
```

## Ishlatish

```
uzcode dastur.uz            dasturni ishga tushirish
uzcode                      interaktiv rejim (uz> ...)
uzcode --python dastur.uz   kodning Python'dagi ko'rinishi (o'rganish uchun)
```

**Python o'rnatilmagan kompyuterlar uchun .exe:** bir marta `pip install pyinstaller`, keyin
`pyinstaller --onefile --name uzcode uzcode.py` — `dist\uzcode.exe` ni istalgan Windows kompyuterga ko'chirish mumkin.

## Til qo'llanmasi

| UZCODE | Ma'nosi |
|---|---|
| `agar` / `aksagar` / `aks_holda` | shart |
| `toki shart:` | shart bajarilguncha takrorlash |
| `takrorla x ichida royxat:` | ro'yxat bo'ylab takrorlash |
| `toxtat` / `davom_et` | siklni to'xtatish / keyingi qadamga o'tish |
| `funksiya nom(a, b=2):` / `qaytar` | funksiya |
| `klass Nom(Ota):` / `boshlash` / `bu` / `ota` | klass, konstruktor, o'zi, ota klass |
| `urinib_kor:` / `xato_bolsa e:` / `nihoyat:` | xatoni ushlash |
| `xato_chiqar "xabar"` | xato chiqarish |
| `olib_kel matematika` | modul ulash |
| `umumiy x` | funksiya ichida tashqi o'zgaruvchini o'zgartirish |
| `otkaz` | hech narsa qilmaslik |
| `va`, `yoki`, `emas`, `ichida`, `emas ichida` | mantiqiy amallar |
| `Rost`, `Yolg'on`, `Bo'sh` | qiymatlar |

Apostrofli yozuvlar ham ishlaydi: `urinib_ko'r`, `xato_bo'lsa`, `o'tkaz`, `Yolgʻon`, `Bo‘sh`.

**Amallar:** `+ - * / // % **`, `== != < > <= >=`, `+= -= *= /= %=`, `a, b = b, a`, `r[1:3]`

**Matnga qiymat qo'yish:** `f"Salom, {ism}! Yoshing {yosh + 1} da"`

### Ichki funksiyalar
`chiqar(..., ajrat=" ", oxiri="\n")`, `kirit("savol")`, `son()`, `kasr()`, `matn()`, `mantiq()`, `turi()`,
`oraliq()`, `uzunlik()`, `yigindi()`, `eng_katta()`, `eng_kichik()`, `tartiblangan(r, teskari=Rost)`,
`teskari()`, `yaxlitla(x, 2)`, `mutlaq()`, `royxat()`, `lugat()`, `juftla()`, `raqamla()`, `hammasi()`,
`birortasi()`, `belgi()`, `belgi_kodi()`, `fayl_oqi()`, `fayl_yoz()`, `fayl_qosh()`, `ekranni_tozala()`, `chiqish()`

### Metodlar
- **ro'yxat:** `qosh`, `kengaytir`, `joyla`, `olib_tashla`, `chiqarib_ol`, `tozala`, `tartibla`, `teskari`, `indeks`, `sana`, `nusxa`
- **matn:** `katta_harf`, `kichik_harf`, `bosh_harf`, `sarlavha`, `ajrat`, `birlashtir`, `almashtir`, `qirq`, `boshlanadimi`, `tugaydimi`, `top`, `sana`, `raqammi`, `harfmi`
- **lug'at:** `kalitlar`, `qiymatlar`, `juftlar`, `ol`, `olib_tashla`, `yangila`, `tozala`, `nusxa`

### Modullar (`olib_kel`)
- **matematika:** `pi`, `e`, `ildiz`, `daraja`, `sin`, `cos`, `tan`, `log`, `pastga`, `yuqoriga`, `faktorial`, `ekub`
- **tasodifiy:** `son(1, 10)`, `kasr()`, `tanla(r)`, `aralashtir(r)`, `namuna(r, 3)`, `urug(n)`
- **vaqt:** `hozir()`, `sana()`, `soat()`, `yil()`, `oy()`, `kun()`, `sekund()`, `kut(1.5)`
- **tizim:** `argumentlar()`, `chiqish()`, `os`
- **O'z faylingiz:** `olib_kel yordamchi` — shu papkadagi `yordamchi.uz` ni ulaydi (`_` bilan boshlangan nomlar yashirin qoladi)

### Misol
```
olib_kel tasodifiy

klass Oquvchi:
    funksiya boshlash(ism):
        bu.ism = ism
        bu.baholar = []

    funksiya ortacha():
        agar uzunlik(bu.baholar) == 0:
            qaytar 0
        qaytar yaxlitla(yigindi(bu.baholar) / uzunlik(bu.baholar), 1)

ali = Oquvchi("Ali")
takrorla i ichida oraliq(5):
    ali.baholar.qosh(tasodifiy.son(3, 5))
chiqar(f"{ali.ism}: {ali.baholar} -> o'rtacha {ali.ortacha()}")
```

Ko'proq misollar `misollar/` papkasida.

### Xato xabarlari
```
❌ Xato (34-qator): '+' amalini 'matn' va 'son' ustida bajarib bo'lmaydi (maslahat: matn() bilan aylantiring yoki f"...{x}" yozing)
   34 | chiqar("Yosh: " + yosh)
```

## Yangi 1.1: web sayt (`veb` moduli)

HTML fayl yozmasdan, UZCODE'ning o'zida sayt yasash:

```
olib_kel veb

veb.yozuv("Salom bu birinchi uzcode'da qilingan web sayt 😊")
veb.tugma("Salomlashish", "Sizga ham salom! 👋")
veb.uchirish(["✨", "🚀", "💻", "🎉", "⭐"])
veb.ishga_tushir("Salom, UZCODE!")
```

Dastur sahifani xotirada yasab, brauzerda ochadi (fayl yaratilmaydi). To'xtatish: `Ctrl+C`.
Misol: `misollar/veb_sayt.uz`

## Yangi 1.1: VS Code kengaytmasi

Kodni ranglash, shablonlar (`agar`, `takrorla`, `funksiya`, `klass`, `veb` + Tab) va **▶ Ishga tushirish** tugmasi (**F5**).

## Yangilash

`YANGILASH.md` fayliga qarang.

## Misollar

| Fayl | Mavzu |
|---|---|
| `salom.uz` | Birinchi dastur |
| `klasslar.uz` | Klass va meros |
| `tezlik.uz` | Tezlik sinovi |
| `son_topish.uz` | Son topish o'yini |
| `veb_sayt.uz` | Web sayt (`veb` moduli) |
| `ferzlar.uz` | 8 ta ferz masalasi (backtracking) |
| `barcha_imkoniyatlar.uz` | Tilning hamma imkoniyatlari |

## Litsenziya

MIT — `LICENSE` fayliga qarang.
