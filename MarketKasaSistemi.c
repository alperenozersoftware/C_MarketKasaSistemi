/*
 * ============================================================
 *                 MARKET KASA SİSTEMİ
 * ============================================================
 *  Kullanılan konular:
 *    - Değişkenler ve veri tipleri
 *    - printf / scanf
 *    - if - else
 *    - Döngüler (for, while, do-while)
 *    - Diziler
 *    - Fonksiyonlar
 *
 *  Özellikler:
 *    1. Ürün listesini görme (kod, ad, fiyat, stok)
 *    2. Sepete ürün ekleme (stok kontrolü ile)
 *    3. Sepetten ürün çıkarma
 *    4. Sepeti görüntüleme
 *    5. Ödeme alma (nakit / kart), indirim, KDV ve fiş
 *    6. Gün sonu raporu
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* ---------------- AYARLAR ---------------- */

#define URUN_SAYISI 10       /* Markette kaç çeşit ürün var        */
#define INDIRIM_SINIRI 500.0 /* Bu tutarın üstüne indirim yapılır  */
#define INDIRIM_ORANI 10.0   /* İndirim yüzdesi                    */
#define KDV_ORANI 20.0       /* Fiyatlara dahil olan KDV yüzdesi   */

/* Renk kodları. Renkler bozuk görünürse 1 yerine 0 yazın. */
#define RENK_AKTIF 1

#if RENK_AKTIF
#define KIRMIZI "\033[31m"
#define YESIL "\033[32m"
#define SARI "\033[33m"
#define MAVI "\033[36m"
#define NORMAL "\033[0m"
#else
#define KIRMIZI ""
#define YESIL ""
#define SARI ""
#define MAVI ""
#define NORMAL ""
#endif

/* ---------------- VERİLER ----------------
 * Her ürünün bilgisi aynı indekste durur.
 * Örneğin 0. ürün: kodu 101, adı "Ekmek", fiyatı 10 TL, stoğu 50.
 */

int urunKodlari[URUN_SAYISI] = {101, 102, 103, 104, 105,
                                106, 107, 108, 109, 110};

char urunAdlari[URUN_SAYISI][20] = {"Ekmek",  "Süt",     "Yumurta (10'lu)",
                                    "Peynir", "Zeytin",  "Domates (kg)",
                                    "Makarna", "Pirinç (kg)", "Çay (1 kg)",
                                    "Su (5 lt)"};

double fiyatlar[URUN_SAYISI] = {10.0, 35.0, 65.0, 180.0, 140.0,
                                40.0, 25.0, 75.0, 220.0, 30.0};

int stoklar[URUN_SAYISI] = {50, 30, 20, 15, 10, 40, 60, 25, 12, 35};

/* Sepet: her ürün için sepette kaç adet olduğunu tutar */
int sepet[URUN_SAYISI] = {0};

/* Gün sonu raporu için */
int satisSayisi = 0;
double gunlukCiro = 0.0;
double nakitToplam = 0.0;
double kartToplam = 0.0;

/* ============================================================
 *                 YARDIMCI FONKSİYONLAR
 * ============================================================ */

/* Ekranı temizler */
void ekraniTemizle() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* Klavyede kalan karakterleri temizler */
void tamponuTemizle() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

/* Kullanıcı Enter'a basana kadar bekler */
void bekle() {
    printf("\nDevam etmek için Enter'a basın...");
    tamponuTemizle();
}

/* Kullanıcıdan güvenli şekilde tam sayı okur.
 * Harf girilirse tekrar ister. */
int sayiOku(char mesaj[]) {
    int sayi;

    printf("%s", mesaj);
    while (scanf("%d", &sayi) != 1) {
        tamponuTemizle();
        printf(KIRMIZI "Lütfen bir sayı girin: " NORMAL);
    }
    tamponuTemizle();
    return sayi;
}

/* Kullanıcıdan güvenli şekilde ondalıklı sayı okur */
double ondalikOku(char mesaj[]) {
    double sayi;

    printf("%s", mesaj);
    while (scanf("%lf", &sayi) != 1) {
        tamponuTemizle();
        printf(KIRMIZI "Lütfen bir sayı girin: " NORMAL);
    }
    tamponuTemizle();
    return sayi;
}

/* Ürün koduna göre ürünün dizideki yerini (indeksini) bulur.
 * Bulamazsa -1 döndürür. */
int urunBul(int kod) {
    for (int i = 0; i < URUN_SAYISI; i++) {
        if (urunKodlari[i] == kod) {
            return i;
        }
    }
    return -1;
}

/* Sepetin toplam tutarını hesaplar */
double sepetToplami() {
    double toplam = 0.0;

    for (int i = 0; i < URUN_SAYISI; i++) {
        toplam = toplam + sepet[i] * fiyatlar[i];
    }
    return toplam;
}

/* Sepette toplam kaç ürün olduğunu sayar */
int sepettekiUrunSayisi() {
    int adet = 0;

    for (int i = 0; i < URUN_SAYISI; i++) {
        adet = adet + sepet[i];
    }
    return adet;
}

/* Sepeti boşaltır */
void sepetiBosalt() {
    for (int i = 0; i < URUN_SAYISI; i++) {
        sepet[i] = 0;
    }
}

/* Yazıyı yazar ve sağına boşluk ekleyerek "genislik" kadar yer kaplatır.
 * Neden gerekli? printf'teki %-18s gibi ayarlar Türkçe harfleri
 * (ç, ğ, ı, ö, ş, ü...) 2 harf sayar, bu yüzden tablolar kayar.
 * Türkçe bir harf bellekte 2 bayt tutar: ilk baytın değeri 192 veya
 * daha büyüktür, ikinci baytın değeri 128 ile 191 arasındadır.
 * Biz ikinci baytları saymayarak gerçek harf sayısını buluyoruz. */
void solaYasla(char yazi[], int genislik) {
    int harfSayisi = 0;

    for (int i = 0; yazi[i] != '\0'; i++) {
        int bayt = (unsigned char)yazi[i];
        if (bayt < 128 || bayt >= 192) {
            harfSayisi++;
        }
    }

    printf("%s", yazi);
    for (int i = harfSayisi; i < genislik; i++) {
        printf(" ");
    }
}

/* Başlık çizer */
void baslikYaz(char baslik[]) {
    printf(MAVI "==================================================\n");
    printf("   %s\n", baslik);
    printf("==================================================\n" NORMAL);
}

/* ============================================================
 *                 MENÜ FONKSİYONLARI
 * ============================================================ */

/* Ana menüyü gösterir */
void menuGoster() {
    ekraniTemizle();
    baslikYaz("MARKET KASA SİSTEMİ");
    printf("  [1] Ürün Listesi\n");
    printf("  [2] Sepete Ürün Ekle\n");
    printf("  [3] Sepetten Ürün Çıkar\n");
    printf("  [4] Sepeti Görüntüle\n");
    printf("  [5] Ödeme Al\n");
    printf("  [6] Gün Sonu Raporu\n");
    printf("  [0] Çıkış\n");
    printf("--------------------------------------------------\n");
    printf("  Sepette %d ürün var | Tutar: %.2f TL\n",
           sepettekiUrunSayisi(), sepetToplami());
    printf("--------------------------------------------------\n");
}

/* 1. Ürün listesini tablo şeklinde gösterir */
void urunleriListele() {
    baslikYaz("ÜRÜN LİSTESİ");
    printf("  %-6s ", "Kod");
    solaYasla("Ürün", 18);
    printf(" %10s %6s\n", "Fiyat", "Stok");
    printf("  ----------------------------------------------\n");

    for (int i = 0; i < URUN_SAYISI; i++) {
        printf("  %-6d ", urunKodlari[i]);
        solaYasla(urunAdlari[i], 18);
        printf(" %7.2f TL ", fiyatlar[i]);

        if (stoklar[i] == 0) {
            printf(KIRMIZI "%6s" NORMAL "\n", "YOK");
        } else if (stoklar[i] < 5) {
            printf(SARI "%6d" NORMAL "\n", stoklar[i]);
        } else {
            printf("%6d\n", stoklar[i]);
        }
    }
}

/* 2. Sepete ürün ekler */
void sepeteEkle() {
    ekraniTemizle();
    urunleriListele();

    int kod = sayiOku("\n  Ürün kodu (iptal için 0): ");
    if (kod == 0) {
        return;
    }

    int indeks = urunBul(kod);
    if (indeks == -1) {
        printf(KIRMIZI "  Bu kodda bir ürün yok!\n" NORMAL);
        bekle();
        return;
    }

    /* Sepetteki ürünler henüz satılmadı, stoktan düşülmedi.
     * O yüzden kalan stoğu hesaplarken sepettekileri çıkarıyoruz. */
    int kalanStok = stoklar[indeks] - sepet[indeks];
    if (kalanStok == 0) {
        printf(KIRMIZI "  Bu ürün stokta kalmadı!\n" NORMAL);
        bekle();
        return;
    }

    printf("  Seçilen ürün: %s (%.2f TL)\n", urunAdlari[indeks],
           fiyatlar[indeks]);
    int adet = sayiOku("  Adet: ");

    if (adet <= 0) {
        printf(KIRMIZI "  Adet 0'dan büyük olmalı!\n" NORMAL);
    } else if (adet > kalanStok) {
        printf(KIRMIZI "  Yetersiz stok! En fazla %d adet ekleyebilirsiniz.\n"
               NORMAL, kalanStok);
    } else {
        sepet[indeks] = sepet[indeks] + adet;
        printf(YESIL "  %d adet %s sepete eklendi.\n" NORMAL, adet,
               urunAdlari[indeks]);
    }
    bekle();
}

/* 4. Sepeti gösterir. Sepet boşsa 0, doluysa 1 döndürür. */
int sepetiGoster() {
    baslikYaz("SEPET");

    if (sepettekiUrunSayisi() == 0) {
        printf(SARI "  Sepetiniz boş.\n" NORMAL);
        return 0;
    }

    printf("  %-6s ", "Kod");
    solaYasla("Ürün", 18);
    printf(" %5s %12s\n", "Adet", "Tutar");
    printf("  ----------------------------------------------\n");

    for (int i = 0; i < URUN_SAYISI; i++) {
        if (sepet[i] > 0) {
            printf("  %-6d ", urunKodlari[i]);
            solaYasla(urunAdlari[i], 18);
            printf(" %5d %9.2f TL\n", sepet[i], sepet[i] * fiyatlar[i]);
        }
    }

    printf("  ----------------------------------------------\n");
    printf("  %-31s %9.2f TL\n", "TOPLAM", sepetToplami());
    return 1;
}

/* 3. Sepetten ürün çıkarır */
void sepettenCikar() {
    ekraniTemizle();
    if (sepetiGoster() == 0) {
        bekle();
        return;
    }

    int kod = sayiOku("\n  Çıkarılacak ürünün kodu (iptal için 0): ");
    if (kod == 0) {
        return;
    }

    int indeks = urunBul(kod);
    if (indeks == -1 || sepet[indeks] == 0) {
        printf(KIRMIZI "  Bu ürün sepette yok!\n" NORMAL);
        bekle();
        return;
    }

    printf("  Sepette %d adet %s var.\n", sepet[indeks], urunAdlari[indeks]);
    int adet = sayiOku("  Kaç adet çıkarılsın: ");

    if (adet <= 0 || adet > sepet[indeks]) {
        printf(KIRMIZI "  Geçersiz adet!\n" NORMAL);
    } else {
        sepet[indeks] = sepet[indeks] - adet;
        printf(YESIL "  %d adet %s sepetten çıkarıldı.\n" NORMAL, adet,
               urunAdlari[indeks]);
    }
    bekle();
}

/* Para üstünü banknot ve bozuk paralara ayırır.
 * Kuruş hatası olmasın diye hesap kuruş cinsinden (tam sayı) yapılır. */
void paraUstuDagilimi(double paraUstu) {
    int kurus = (int)(paraUstu * 100 + 0.5);

    int degerler[10] = {20000, 10000, 5000, 2000, 1000,
                        500,   100,   50,   25,   10};
    char adlar[10][10] = {"200 TL", "100 TL", "50 TL", "20 TL", "10 TL",
                          "5 TL",   "1 TL",   "50 kr", "25 kr", "10 kr"};

    printf("  Para üstü dağılımı:\n");
    for (int i = 0; i < 10; i++) {
        int adet = kurus / degerler[i];
        if (adet > 0) {
            printf("    %-7s x %d\n", adlar[i], adet);
            kurus = kurus % degerler[i];
        }
    }
}

/* Fişi ekrana yazdırır */
void fisYazdir(double araToplam, double indirim, double odenecek,
               int odemeTipi, double verilenPara) {
    double kdv = odenecek * KDV_ORANI / (100 + KDV_ORANI);

    ekraniTemizle();
    printf("\n");
    printf("  **************\n");
    printf("  *            C MARKET A.Ş.               *\n");
    printf("  *        Fiş No: %04d                    *\n", satisSayisi);
    printf("  **************\n");

    for (int i = 0; i < URUN_SAYISI; i++) {
        if (sepet[i] > 0) {
            printf("  ");
            solaYasla(urunAdlari[i], 18);
            printf(" %3d x %7.2f\n", sepet[i], fiyatlar[i]);
            printf("  %40.2f TL\n", sepet[i] * fiyatlar[i]);
        }
    }

    printf("  ------------------------------------------\n");
    printf("  %-25s %13.2f TL\n", "Ara Toplam", araToplam);
    if (indirim > 0) {
        printf("  ");
        solaYasla("İndirim (%10)", 25);
        printf(" %13.2f TL\n", -indirim);
    }
    printf("  ");
    solaYasla("KDV (dahil, %20)", 25);
    printf(" %13.2f TL\n", kdv);
    printf("  ==========================================\n");
    printf("  %-25s %13.2f TL\n", "TOPLAM", odenecek);
    printf("  ==========================================\n");

    if (odemeTipi == 1) {
        printf("  %-25s %13.2f TL\n", "Nakit", verilenPara);
        printf("  ");
        solaYasla("Para Üstü", 25);
        printf(" %13.2f TL\n", verilenPara - odenecek);
    } else {
        printf("  ");
        solaYasla("Ödeme", 25);
        printf("      KREDİ KARTI\n");
    }

    printf("  ------------------------------------------\n");
    printf("       Bizi tercih ettiğiniz için teşekkürler!\n\n");
}

/* 5. Ödeme alır, stoğu düşer, fişi yazdırır */
void odemeAl() {
    ekraniTemizle();
    if (sepetiGoster() == 0) {
        bekle();
        return;
    }

    double araToplam = sepetToplami();
    double indirim = 0.0;

    if (araToplam >= INDIRIM_SINIRI) {
        indirim = araToplam * INDIRIM_ORANI / 100;
        printf(YESIL "  %.0f TL üzeri alışveriş: %%%.0f indirim uygulandı!\n"
               NORMAL, INDIRIM_SINIRI, INDIRIM_ORANI);
    }

    double odenecek = araToplam - indirim;
    printf("  Ödenecek tutar: " YESIL "%.2f TL\n" NORMAL, odenecek);

    printf("\n  [1] Nakit\n  [2] Kredi Kartı\n  [0] İptal\n");
    int odemeTipi = sayiOku("  Ödeme tipi: ");

    double verilenPara = 0.0;

    if (odemeTipi == 0) {
        return;
    } else if (odemeTipi == 1) {
        verilenPara = ondalikOku("  Müşterinin verdiği para: ");

        while (verilenPara < odenecek) {
            printf(KIRMIZI "  Yetersiz! %.2f TL eksik.\n" NORMAL,
                   odenecek - verilenPara);
            verilenPara = ondalikOku("  Müşterinin verdiği para: ");
        }
    } else if (odemeTipi != 2) {
        printf(KIRMIZI "  Geçersiz seçim!\n" NORMAL);
        bekle();
        return;
    }

    /* Satış tamamlandı: rapor bilgilerini güncelle */
    satisSayisi++;
    gunlukCiro = gunlukCiro + odenecek;
    if (odemeTipi == 1) {
        nakitToplam = nakitToplam + odenecek;
    } else {
        kartToplam = kartToplam + odenecek;
    }

    fisYazdir(araToplam, indirim, odenecek, odemeTipi, verilenPara);

    if (odemeTipi == 1 && verilenPara > odenecek) {
        paraUstuDagilimi(verilenPara - odenecek);
    }

    /* Satılan ürünleri stoktan düş, sepeti boşalt */
    for (int i = 0; i < URUN_SAYISI; i++) {
        stoklar[i] = stoklar[i] - sepet[i];
    }
    sepetiBosalt();

    bekle();
}

/* 6. Gün sonu raporu */
void raporGoster() {
    ekraniTemizle();
    baslikYaz("GÜN SONU RAPORU");

    printf("  ");
    solaYasla("Satış sayısı", 25);
    printf(" %10d\n", satisSayisi);
    printf("  ");
    solaYasla("Nakit satışlar", 25);
    printf(" %10.2f TL\n", nakitToplam);
    printf("  ");
    solaYasla("Kartlı satışlar", 25);
    printf(" %10.2f TL\n", kartToplam);
    printf("  ----------------------------------------------\n");
    printf("  ");
    solaYasla("TOPLAM CİRO", 25);
    printf(" " YESIL "%10.2f TL\n" NORMAL, gunlukCiro);

    if (satisSayisi > 0) {
        printf("  %-25s %10.2f TL\n", "Ortalama sepet",
               gunlukCiro / satisSayisi);
    }

    printf("\n  Stoğu azalan ürünler (5'ten az):\n");
    int azalanVar = 0;
    for (int i = 0; i < URUN_SAYISI; i++) {
        if (stoklar[i] < 5) {
            printf(SARI "    - %s (%d adet kaldı)\n" NORMAL, urunAdlari[i],
                   stoklar[i]);
            azalanVar = 1;
        }
    }
    if (azalanVar == 0) {
        printf("    Yok\n");
    }

    bekle();
}

/* ============================================================
 *                        ANA PROGRAM
 * ============================================================ */

int main() {
#ifdef _WIN32
    /* Windows konsolunda Türkçe karakterler ve renkler düzgün görünsün */
    system("chcp 65001 > nul");
#endif

    int secim;

    do {
        menuGoster();
        secim = sayiOku("  Seçiminiz: ");

        if (secim == 1) {
            ekraniTemizle();
            urunleriListele();
            bekle();
        } else if (secim == 2) {
            sepeteEkle();
        } else if (secim == 3) {
            sepettenCikar();
        } else if (secim == 4) {
            ekraniTemizle();
            sepetiGoster();
            bekle();
        } else if (secim == 5) {
            odemeAl();
        } else if (secim == 6) {
            raporGoster();
        } else if (secim == 0) {
            ekraniTemizle();
            printf("  İyi günler! Program kapatılıyor...\n\n");
        } else {
            printf(KIRMIZI "  Geçersiz seçim!\n" NORMAL);
            bekle();
        }
    } while (secim != 0);

    return 0;
}