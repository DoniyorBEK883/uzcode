# UZCODE 2.0 — o'zbekcha dasturlash tili

UZCODE — kalit so'zlari, funksiyalari va xato xabarlari to'liq o'zbek tilida bo'lgan dasturlash tili.
2.0 versiya C++17 da qaytadan yozildi va Python talab qilmaydi.

```
Kod (.uz) -> Lexer -> Parser -> AST -> interpretator (C++)
```

## O'rnatish

**Windows:** arxivni to'liq oching (Extract All) va `ornatish.bat` ni ikki marta bosing.

**Linux / macOS:** `sh ornatish.sh` (g++ 9 yoki yangisi kerak)

**Qo'lda yig'ish:**
```
g++ -std=c++17 -O2 -pthread uzcode.cpp -o uzcode
x86_64-w64-mingw32-g++ -std=c++17 -O2 -static -pthread uzcode.cpp -o uzcode.exe -lws2_32 -lshell32 -Wl,--stack,67108864
```

Tekshirish — yangi terminal oching: `uzcode --versiya`

## Ishlatish

```
uzcode dastur.uz    dasturni ishga tushirish
uzcode              interaktiv rejim (uz> ...)
```

## 1.1 dan farqlari
- Butun sonlar 64 bit: juda katta natijada "Son juda katta" xatosi chiqadi (masalan, faktorial 20 gacha).
- `uzcode --python` olib tashlandi.
- Harf kattaligini o'zgartirish faqat lotin va kirill harflarida ishlaydi.
- O'zaro bir-biriga bog'langan obyektlar xotiradan dastur tugaganda tozalanadi.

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

## Web sayt (`veb` moduli)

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

## VS Code kengaytmasi

Kodni ranglash, shablonlar (`agar`, `takrorla`, `funksiya`, `klass`, `veb` + Tab) va **▶ Ishga tushirish** tugmasi (**F5**).

## Yangilash

`YANGILASH.md` fayliga qarang.
