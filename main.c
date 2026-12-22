#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_GOREV   2000
#define PERSONEL_SAYISI   4
#define MAX_DEGER   1000000
#define MAX_SIM_SAATI   5000000
#define SAYFA       20
#ifndef GECIS_SURESI
#define GECIS_SURESI 1
#endif

// Ayni konumdaki isler icin bonus ve starvation onleyici yaslandirma (aging) katsayilari
#define KONUM_BONUSU 2.5
#define BEKLEME_PUANI 0.05
#define HENUZ_GELMEDI 0
#define BEKLIYOR      1
#define DEVAM_EDIYOR  2
#define TAMAMLANDI    3
#define SJF       1
#define PRIORITY  2
#define RR        3
#define OZEL      4

char *konum_adlari[5] = {"LAB_A", "LAB_B", "DERSLIK_1", "DERSLIK_2", "DERSLIK_3"};
char *durum_adlari[4] = {"Sisteme Girmedi", "Bekliyor", "Islemde", "Tamamlandi"};

struct Islem {
    int id;
    int gelis;
    int sure;
    int oncelik;
    int konum;
    char tur[40];
    int kalan;
    int durum;
    int gorevli_id; 
    int ilk_baslama;
    int bitis;
    int bitiren;
};

struct Gorevli {
    int gorev;
    int son_konum;
    int gecis_kalan;
    int calisilan;
    int dilim;
};

struct Islem gorevler[MAX_GOREV];
int gorev_sayisi = 0;

struct Gorevli tekn[PERSONEL_SAYISI];

int simulasyonSaati = 0;
int algo = 0;
int quantum = 0;

// Round Robin dairesel kuyruk yapisi
int rrKuyrugu[MAX_GOREV];
int rrKuyrugu_bas = 0;
int rrKuyrugu_say = 0;

int tamamlanan = 0;
long toplam_bekleme = 0;
long toplam_sistemde = 0;
int son_bitis = -1;

int sayi_mi(char *s) {
    int i = 0;
    while (s[i] != '\0' && s[i] != '\n' && s[i] != '\r') {
        if (s[i] < '0' || s[i] > '9') return 0;
        i++;
    }
    if (i == 0) return 0;
    return 1;
}

int sayi_al(char *mesaj, int alt, int ust) {
    char satir[100];
    int deger;
    while (1) {
        printf("%s", mesaj);
        if (fgets(satir, sizeof(satir), stdin) == NULL) {
            printf("\nGirdi bitti, program kapaniyor.\n");
            exit(0);
        }
        
        if (strchr(satir, '\n') == NULL) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
        }

        if (sayi_mi(satir)) {
            deger = atoi(satir);
            if (deger >= alt && deger <= ust) return deger;
        }
        printf("Gecersiz giris! %d ile %d arasinda bir sayi giriniz.\n", alt, ust);
    }
}

void hata_yaz(int satir_no, char *neden) {
    printf("  Satir %d reddedildi: %s\n", satir_no, neden);
}

void id_ye_gore_sirala(void) {
    int i, j, degisti;
    struct Islem gecici;
    for (i = 0; i < gorev_sayisi - 1; i++) {
        degisti = 0;
        for (j = 0; j < gorev_sayisi - 1 - i; j++) {
            if (gorevler[j].id > gorevler[j + 1].id) {
                gecici = gorevler[j];
                gorevler[j] = gorevler[j + 1];
                gorevler[j + 1] = gecici;
                degisti = 1;
            }
        }
        if (degisti == 0) break;
    }
}

int dosya_oku(char *yol) {
    FILE *f;
    char satir[500];
    char p[7][64];
    int satir_no = 0;
    int reddedilen = 0;
    int i, alan, uzunluk, c, konum, ayni_id_var;
    long temp_id;

    gorev_sayisi = 0;
    f = fopen(yol, "r");
    if (f == NULL) {
        printf("HATA: '%s' dosyasi acilamadi.\n", yol);
        return 0;
    }

    while (fgets(satir, sizeof(satir), f) != NULL) {
        satir_no++;

        uzunluk = strlen(satir);
        if (uzunluk > 0 && satir[uzunluk - 1] != '\n' && !feof(f)) {
            while ((c = fgetc(f)) != '\n' && c != EOF) { }
            hata_yaz(satir_no, "satir cok uzun");
            reddedilen++;
            continue;
        }

        i = 0;
        while (satir[i] == ' ' || satir[i] == '\t') i++;
        if (satir[i] == '\0' || satir[i] == '\n' || satir[i] == '\r' || satir[i] == '#') continue;

        alan = sscanf(satir, "%63s %63s %63s %63s %63s %63s %63s",
                      p[0], p[1], p[2], p[3], p[4], p[5], p[6]);
        if (alan < 6) { hata_yaz(satir_no, "eksik alan"); reddedilen++; continue; }
        if (alan > 6) { hata_yaz(satir_no, "fazla alan"); reddedilen++; continue; }

        if (!sayi_mi(p[0])) {
            hata_yaz(satir_no, "ID pozitif bir tam sayi olmali"); reddedilen++; continue; }
        
        // strtol ile guvenli limit kontrolu
        temp_id = strtol(p[0], NULL, 10);
        if (temp_id <= 0 || temp_id > 2147483647) {
            hata_yaz(satir_no, "ID gecerli pozitif bir tamsayi olmali"); reddedilen++; continue; }

        if (!sayi_mi(p[1]) || atoi(p[1]) > MAX_DEGER) {
            hata_yaz(satir_no, "GELIS ZAMANI gecersiz"); reddedilen++; continue; }
        if (!sayi_mi(p[2]) || atoi(p[2]) <= 0 || atoi(p[2]) > MAX_DEGER) {
            hata_yaz(satir_no, "SURE gecersiz (0'dan buyuk olmali)"); reddedilen++; continue; }
        if (!sayi_mi(p[3]) || atoi(p[3]) < 1 || atoi(p[3]) > 5) {
            hata_yaz(satir_no, "ONCELIK 1-5 arasinda olmali"); reddedilen++; continue; }
        if (strlen(p[4]) > 39) {
            hata_yaz(satir_no, "GOREV_TURU en fazla 39 karakter olabilir"); reddedilen++; continue; }

        konum = -1;
        for (i = 0; i < 5; i++) {
            if (strcmp(p[5], konum_adlari[i]) == 0) konum = i;
        }
        if (konum == -1) {
            hata_yaz(satir_no, "KONUM gecersiz"); reddedilen++; continue; }

        ayni_id_var = 0;
        for (i = 0; i < gorev_sayisi; i++) {
            if (gorevler[i].id == (int)temp_id) ayni_id_var = 1;
        }
        if (ayni_id_var) {
            hata_yaz(satir_no, "bu ID daha once kullanilmis"); reddedilen++; continue; }

        if (gorev_sayisi >= MAX_GOREV) {
            hata_yaz(satir_no, "kapasite doldu"); reddedilen++; continue; }

        gorevler[gorev_sayisi].id = (int)temp_id;
        gorevler[gorev_sayisi].gelis = atoi(p[1]);
        gorevler[gorev_sayisi].sure = atoi(p[2]);
        gorevler[gorev_sayisi].oncelik = atoi(p[3]);
        strcpy(gorevler[gorev_sayisi].tur, p[4]);
        gorevler[gorev_sayisi].konum = konum;
        gorev_sayisi++;
    }
    fclose(f);

    id_ye_gore_sirala();
    printf("Dosya okundu: %d gecerli gorev, %d satir reddedildi.\n", gorev_sayisi, reddedilen);
    return 1;
}

void kuyruga_ekle(int g) {
    rrKuyrugu[(rrKuyrugu_bas + rrKuyrugu_say) % MAX_GOREV] = g;
    rrKuyrugu_say++;
}

int rrKuyrugutan_al(void) {
    int g = rrKuyrugu[rrKuyrugu_bas];
    rrKuyrugu_bas = (rrKuyrugu_bas + 1) % MAX_GOREV;
    rrKuyrugu_say--;
    return g;
}

void ata(int t, int g) {
    tekn[t].gorev = g;
    tekn[t].dilim = 0;

    tekn[t].gecis_kalan = 0;
    if (tekn[t].son_konum != -1 && tekn[t].son_konum != gorevler[g].konum) {
        tekn[t].gecis_kalan = GECIS_SURESI;
    }
    tekn[t].son_konum = gorevler[g].konum;

    gorevler[g].durum = DEVAM_EDIYOR;
    gorevler[g].gorevli_id = t;

    if (gorevler[g].ilk_baslama == -1) {
        gorevler[g].ilk_baslama = simulasyonSaati + tekn[t].gecis_kalan;
    }
}

int sec_sjf_priority(void) {
    int g, en_iyi = -1;
    int anahtar, en_iyi_anahtar = 0;

    for (g = 0; g < gorev_sayisi; g++) {
        if (gorevler[g].durum != BEKLIYOR) continue;

        if (algo == SJF) anahtar = gorevler[g].sure;
        else anahtar = gorevler[g].oncelik;

        if (en_iyi == -1) {
            en_iyi = g;
            en_iyi_anahtar = anahtar;
        } else if (anahtar < en_iyi_anahtar) {
            en_iyi = g;
            en_iyi_anahtar = anahtar;
        } else if (anahtar == en_iyi_anahtar && gorevler[g].gelis < gorevler[en_iyi].gelis) {
            en_iyi = g; 
        }
    }
    return en_iyi;
}
// benim algoritmam
double ozel_puan(int t, int g) {
    double puan = gorevler[g].sure;
    if (tekn[t].son_konum == gorevler[g].konum) puan = puan + KONUM_BONUSU;
    puan = puan + BEKLEME_PUANI * (simulasyonSaati - gorevler[g].gelis);
    return puan;
}

void ozel_atama(void) {
    int t, g, en_g;
    double puan, en_puan;

    for (t = 0; t < PERSONEL_SAYISI; t++) { 
        if (tekn[t].gorev != -1) continue; 

        en_g = -1;
        en_puan = 0;

        for (g = 0; g < gorev_sayisi; g++) { 
            if (gorevler[g].durum != BEKLIYOR) continue;
            puan = ozel_puan(t, g);
            
            if (en_g == -1 || puan > en_puan) {
                en_g = g;
                en_puan = puan;
            }
        }
        
        if (en_g != -1) {
            ata(t, en_g);
        }
    }
}

void atamalari_yap(void) {
    int t, g;

    if (algo == RR) {
        for (t = 0; t < PERSONEL_SAYISI; t++) {
            if (tekn[t].gorev == -1 && rrKuyrugu_say > 0) {
                g = rrKuyrugutan_al();
                ata(t, g);
            }
        }
    } else if (algo == OZEL) {
        ozel_atama();
    } else {
        for (t = 0; t < PERSONEL_SAYISI; t++) {
            if (tekn[t].gorev != -1) continue;
            g = sec_sjf_priority();
            if (g == -1) break;
            ata(t, g);
        }
    }
}

void gelisleri_isle(void) {
    int g;
    for (g = 0; g < gorev_sayisi; g++) {
        if (gorevler[g].durum == HENUZ_GELMEDI && gorevler[g].gelis <= simulasyonSaati) {
            gorevler[g].durum = BEKLIYOR;
            if (algo == RR) kuyruga_ekle(g);
        }
    }
}

void simulasyonu_sifirla(void) {
    int i;
    for (i = 0; i < gorev_sayisi; i++) {
        gorevler[i].kalan = gorevler[i].sure;
        gorevler[i].durum = HENUZ_GELMEDI;
        gorevler[i].gorevli_id = -1;
        gorevler[i].ilk_baslama = -1;
        gorevler[i].bitis = -1;
        gorevler[i].bitiren = -1;
    }
    for (i = 0; i < PERSONEL_SAYISI; i++) {
        tekn[i].gorev = -1;
        tekn[i].son_konum = -1;
        tekn[i].gecis_kalan = 0;
        tekn[i].calisilan = 0;
        tekn[i].dilim = 0;
    }
    simulasyonSaati = 0;
    rrKuyrugu_bas = 0;
    rrKuyrugu_say = 0;
    tamamlanan = 0;
    toplam_bekleme = 0;
    toplam_sistemde = 0;
    son_bitis = -1;

    gelisleri_isle();
    atamalari_yap();
}

void bir_birim_ilerlet(void) {
    int t, g;

    for (t = 0; t < PERSONEL_SAYISI; t++) {
        if (tekn[t].gorev == -1) continue;

        if (tekn[t].gecis_kalan > 0) {
            tekn[t].gecis_kalan--; //yoldaysa yol süresi azalıyor
            continue;
        }

        g = tekn[t].gorev;

        gorevler[g].kalan--; //işteyse iş süresi azalıyor
        tekn[t].calisilan++;
        tekn[t].dilim++;

        if (gorevler[g].kalan == 0) {
            gorevler[g].durum = TAMAMLANDI;
            gorevler[g].bitis = simulasyonSaati + 1;
            gorevler[g].bitiren = t;
            gorevler[g].gorevli_id = -1;
            tekn[t].gorev = -1;

            tamamlanan++;
            toplam_bekleme = toplam_bekleme + (gorevler[g].bitis - gorevler[g].gelis - gorevler[g].sure);
            toplam_sistemde = toplam_sistemde + (gorevler[g].bitis - gorevler[g].gelis);
            if (gorevler[g].bitis > son_bitis) son_bitis = gorevler[g].bitis;
        }
    }

    simulasyonSaati++;

    gelisleri_isle();

    if (algo == RR) {
        for (t = 0; t < PERSONEL_SAYISI; t++) {
            if (tekn[t].gorev != -1 && tekn[t].dilim >= quantum) {
                g = tekn[t].gorev;
                gorevler[g].durum = BEKLIYOR;
                gorevler[g].gorevli_id = -1;
                kuyruga_ekle(g);
                tekn[t].gorev = -1;
            }
        }
    }

    atamalari_yap();
}

void hedefe_git(int hedef) {
    if (hedef == simulasyonSaati) return;
    if (hedef < simulasyonSaati) simulasyonu_sifirla();

    while (simulasyonSaati < hedef) {
        if (tamamlanan == gorev_sayisi) {
            simulasyonSaati = hedef;
            break;
        }
        bir_birim_ilerlet();
    }
}

char *algo_adi(void) {
    if (algo == SJF) return "Shortest Job";
    if (algo == PRIORITY) return "Priority";
    if (algo == RR) return "Round Robin";
    if (algo == OZEL) return "Kendi Algoritma (Konum Duyarli)";
    return "Secilmedi";
}

void tablo_baslik(void) {
    printf("%-8s %-7s %-6s %-8s %-15s %-10s %-6s\n",
           "ID", "Gelis", "Sure", "Oncelik", "Durum", "Gorevli", "Kalan");
    printf("------------------------------------------------------------------\n");
}

void tablo_satir(int g) {
    char tek[20];
    if (gorevler[g].gorevli_id == -1) strcpy(tek, "-");
    else sprintf(tek, "T%d", gorevler[g].gorevli_id + 1);

    printf("%-8d %-7d %-6d %-8d %-15s %-10s %-6d\n",
           gorevler[g].id, gorevler[g].gelis, gorevler[g].sure, gorevler[g].oncelik,
           durum_adlari[gorevler[g].durum], tek, gorevler[g].kalan);
}

void gorevleri_listele(int durum) {
    int g, toplam = 0, yazilan = 0;
    char cevap[20];

    for (g = 0; g < gorev_sayisi; g++) {
        if (durum == -1 || gorevler[g].durum == durum) toplam++;
    }
    if (toplam == 0) {
        printf("Listelenecek gorev yok.\n");
        return;
    }

    tablo_baslik();
    for (g = 0; g < gorev_sayisi; g++) {
        if (durum != -1 && gorevler[g].durum != durum) continue;
        tablo_satir(g);
        yazilan++;

        if (yazilan % SAYFA == 0 && yazilan < toplam) {
            printf("-- %d/%d gosterildi. Devam icin Enter, cikmak icin q: ", yazilan, toplam);
            if (fgets(cevap, sizeof(cevap), stdin) == NULL) return;
            if (cevap[0] == 'q' || cevap[0] == 'Q') return;
        }
    }
    printf("Toplam %d gorev listelendi.\n", toplam);
}

void durumuna_gore_listele(void) {
    int secim;
    printf("\n1 - Sisteme Girmedi\n2 - Bekliyor\n3 - Islemde\n4 - Tamamlandi\n0 - Vazgec\n");
    secim = sayi_al("Durum seciniz: ", 0, 4);
    if (secim == 0) return;
    gorevleri_listele(secim - 1);
}

void gorev_sorgula(void) {
    int id, g, bulunan = -1;

    id = sayi_al("Gorev ID: ", 1, 2147483647);
    for (g = 0; g < gorev_sayisi; g++) {
        if (gorevler[g].id == id) bulunan = g;
    }
    if (bulunan == -1) {
        printf("%d numarali gorev bulunamadi.\n", id);
        return;
    }
    g = bulunan;

    printf("\n--- Gorev %d ---\n", gorevler[g].id);
    printf("Gorev turu         : %s\n", gorevler[g].tur);
    printf("Konum              : %s\n", konum_adlari[gorevler[g].konum]);
    printf("Gelis Zamani       : %d\n", gorevler[g].gelis);
    printf("Toplam sure        : %d\n", gorevler[g].sure);
    printf("Oncelik            : %d\n", gorevler[g].oncelik);
    printf("Durum              : %s\n", durum_adlari[gorevler[g].durum]);
    if (gorevler[g].gorevli_id == -1) printf("Guncel Gorevli     : -\n");
    else printf("Guncel Gorevli     : T%d\n", gorevler[g].gorevli_id + 1);
    printf("Kalan sure         : %d\n", gorevler[g].kalan);

    if (gorevler[g].ilk_baslama == -1) printf("Ilk baslama zamani : -\n");
    else printf("Ilk baslama zamani : %d\n", gorevler[g].ilk_baslama);

    if (gorevler[g].durum == TAMAMLANDI) {
        printf("Tamamlanma zamani  : %d\n", gorevler[g].bitis);
        printf("Isi bitiren        : T%d\n", gorevler[g].bitiren + 1);
        printf("Toplam bekleme     : %d\n", gorevler[g].bitis - gorevler[g].gelis - gorevler[g].sure);
    } else {
        printf("Tamamlanma zamani  : - (henuz bitmedi)\n");
    }
}

void gorevlileri_goster(void) {
    int t, g;
    printf("\n--- Gorevli durumlari (Zaman = %d) ---\n", simulasyonSaati);
    for (t = 0; t < PERSONEL_SAYISI; t++) {
        printf("T%d: ", t + 1);
        if (tekn[t].gorev == -1) {
            printf("BOS");
        } else {
            g = tekn[t].gorev;
            if (tekn[t].gecis_kalan > 0) printf("GECISTE");
            else printf("MESGUL");
            printf(" | Gorev ID: %d | Gorevin kalan suresi: %d", gorevler[g].id, gorevler[g].kalan);
            if (algo == RR) printf(" | Dilimde kalan: %d", quantum - tekn[t].dilim);
        }
        printf(" | Toplam calisilan: %d birim\n", tekn[t].calisilan);
    }
}

void istatistikleri_goster(void) {
    int g, t;
    int sayac[4] = {0, 0, 0, 0};
    int toplam_calisma = 0;

    for (g = 0; g < gorev_sayisi; g++) sayac[gorevler[g].durum]++;

    printf("\n=== Istatistikler ===\n");
    printf("Algoritma          : %s", algo_adi());
    if (algo == RR) printf(" (quantum %d)", quantum);
    printf("\nGuncel Zaman       : %d\n", simulasyonSaati);
    printf("Toplam gorev       : %d\n", gorev_sayisi);
    printf("Sisteme Girmedi    : %d\n", sayac[HENUZ_GELMEDI]);
    printf("Bekliyor           : %d\n", sayac[BEKLIYOR]);
    printf("Islemde            : %d\n", sayac[DEVAM_EDIYOR]);
    printf("Tamamlandi         : %d\n", sayac[TAMAMLANDI]);

    if (tamamlanan > 0) {
        printf("Ortalama bekleme   : %.3f\n", (double)toplam_bekleme / tamamlanan);
        printf("Ortalama sistemde  : %.3f\n", (double)toplam_sistemde / tamamlanan);
    } else {
        printf("Ortalama bekleme   : hesaplanamaz\n");
        printf("Ortalama sistemde  : hesaplanamaz\n");
    }

    if (tamamlanan == gorev_sayisi) printf("Son bitis (Makespan): %d\n", son_bitis);
    else printf("Son bitis (Makespan): henuz tum gorevler bitmedi\n");

    int payda = (tamamlanan == gorev_sayisi && son_bitis > 0) ? son_bitis : simulasyonSaati;

    for (t = 0; t < PERSONEL_SAYISI; t++) {
        toplam_calisma = toplam_calisma + tekn[t].calisilan;
        if (payda == 0) printf("T%d kullanim         : hesaplanamaz\n", t + 1);
        else printf("T%d kullanim         : %%%.3f\n", t + 1, 100.0 * tekn[t].calisilan / payda);
    }
    if (payda == 0) printf("Genel kullanim     : hesaplanamaz\n");
    else printf("Genel kullanim     : %%%.3f\n", 100.0 * toplam_calisma / (PERSONEL_SAYISI * payda));
}

void algoritma_sec(int ilk) {
    int secim, q = 0;

    printf("\n--- Algoritma menusu ---\n");
    printf("1 - Shortest Job\n");
    printf("2 - Priority\n");
    printf("3 - Round Robin\n");
    printf("4 - Kendi Algoritmam\n");
    if (ilk == 0) {
        printf("0 - Vazgec\n");
        secim = sayi_al("Seciminiz: ", 0, 4);
        if (secim == 0) return;
    } else {
        secim = sayi_al("Seciminiz: ", 1, 4);
    }

    if (secim == RR) q = sayi_al("Zaman dilimi (quantum): ", 1, 1000000);

    algo = secim;
    quantum = q;
    simulasyonu_sifirla();
    printf("%s secildi. Simulasyon zaman 0'dan basladi.\n", algo_adi());
}

void menu_yazdir(void) {
    printf("\n==========================================\n");
    printf(" Zaman: %d | Algoritma: %s", simulasyonSaati, algo_adi());
    if (algo == RR) printf(" | Quantum: %d", quantum);
    printf("\n==========================================\n");
    printf(" 1 - Algoritma sec veya degistir\n");
    printf(" 2 - Tum gorevleri listele\n");
    printf(" 3 - Gorevleri durumuna gore listele\n");
    printf(" 4 - Gorev ID ile sorgula\n");
    printf(" 5 - Gorevlilerin durumunu goster\n");
    printf(" 6 - Zamani 1 birim ilerlet\n");
    printf(" 7 - Zamani N birim ilerlet\n");
    printf(" 8 - Belirli bir zamana git\n");
    printf(" 9 - Istatistikleri goster\n");
    printf("10 - Simulasyonu sifirla\n");
    printf(" 0 - Cikis\n");
}

int main(void) {
    char yol[300];
    int secim, n, hedef;
    int devam = 1;

    printf("*** KOU TEKNIK DESTEK YONETIM PANELI ***\n");

    while (1) {
        printf("Gorev dosyasinin yolu (bos birakirsaniz cikilir): ");
        if (fgets(yol, sizeof(yol), stdin) == NULL) return 0;
        yol[strcspn(yol, "\r\n")] = '\0';
        if (yol[0] == '\0') {
            printf("Cikiliyor.\n");
            return 0;
        }
        if (dosya_oku(yol) == 1) {
            if (gorev_sayisi > 0) break;
            printf("Dosyada gecerli gorev yok. Baska dosya deneyin.\n");
        }
    }

    algoritma_sec(1);

    while (devam) {
        menu_yazdir();
        secim = sayi_al("Seciminiz: ", 0, 10);

        if (secim == 1) {
            algoritma_sec(0);
        } else if (secim == 2) {
            gorevleri_listele(-1);
        } else if (secim == 3) {
            durumuna_gore_listele();
        } else if (secim == 4) {
            gorev_sorgula();
        } else if (secim == 5) {
            gorevlileri_goster();
        } else if (secim == 6) {
            if (simulasyonSaati + 1 > MAX_SIM_SAATI) printf("Zaman ust sinirina ulasildi.\n");
            else bir_birim_ilerlet();
            printf("Guncel Zaman: %d\n", simulasyonSaati);
        } else if (secim == 7) {
            n = sayi_al("Kac birim ilerletilsin (N): ", 1, MAX_SIM_SAATI);
            if (simulasyonSaati + n > MAX_SIM_SAATI) printf("Zaman ust siniri (%d) asilamaz.\n", MAX_SIM_SAATI);
            else hedefe_git(simulasyonSaati + n);
            printf("Guncel Zaman: %d\n", simulasyonSaati);
        } else if (secim == 8) {
            hedef = sayi_al("Hedef zaman: ", 0, MAX_SIM_SAATI);
            if (hedef == simulasyonSaati) printf("Zaten bu zamandasiniz, durum degismedi.\n");
            if (hedef < simulasyonSaati) printf("Gecmise donuluyor, simulasyon bastan hesaplaniyor...\n");
            hedefe_git(hedef);
            printf("Guncel Zaman: %d\n", simulasyonSaati);
        } else if (secim == 9) {
            istatistikleri_goster();
        } else if (secim == 10) {
            simulasyonu_sifirla();
            printf("Simulasyon sifirlandi.\n");
        } else if (secim == 0) {
            devam = 0;
        }
    }

    printf("Programdan cikildi.\n");
    return 0;
}
