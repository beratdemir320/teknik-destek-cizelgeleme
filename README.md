# Teknik Destek Çizelgeleme Simülasyonu

Bir kampüsteki teknik destek görevlerini dört teknisyene dağıtan, C ile yazılmış menülü bir çizelgeleme simülasyonu. Teknisyen farklı bir konuma geçtiğinde 1 birim geçiş süresi harcar.

Kocaeli Üniversitesi Bilgisayar Mühendisliği dersi kapsamında yapılmıştır.

## Algoritmalar

- Shortest Job
- Priority (küçük sayı daha öncelikli)
- Round Robin (quantum kullanıcıdan alınır)
- Konum duyarlı özgün algoritma: `puan = süre + konum bonusu (2.5) + 0.05 × bekleme`

## Çalıştırma

```bash
gcc main.c -o cizelgeleme
./cizelgeleme
```

Program açılınca görev dosyası olarak `gorevler.txt` yazılabilir.

## Görev dosyası

Her satır: `ID GELIS SURE ONCELIK GOREV_TURU KONUM`

Öncelik 1-5 arasındadır. Konumlar: `LAB_A`, `LAB_B`, `DERSLIK_1`, `DERSLIK_2`, `DERSLIK_3`. `#` ile başlayan satırlar atlanır.

## Örnek çıktı

Özgün algoritmayla 6. zaman biriminde teknisyenlerin durumu:

```text
--- Gorevli durumlari (Zaman = 6) ---
T1: MESGUL | Gorev ID: 3 | Gorevin kalan suresi: 4 | Toplam calisilan: 6 birim
T2: MESGUL | Gorev ID: 14 | Gorevin kalan suresi: 3 | Toplam calisilan: 6 birim
T3: MESGUL | Gorev ID: 11 | Gorevin kalan suresi: 3 | Toplam calisilan: 6 birim
T4: MESGUL | Gorev ID: 5 | Gorevin kalan suresi: 5 | Toplam calisilan: 6 birim
```

Bütün görevler bittiğinde:

```text
=== Istatistikler ===
Algoritma          : Kendi Algoritma (Konum Duyarli)
Guncel Zaman       : 200
Toplam gorev       : 16
Sisteme Girmedi    : 0
Bekliyor           : 0
Islemde            : 0
Tamamlandi         : 16
Ortalama bekleme   : 4.938
Ortalama sistemde  : 9.000
Son bitis (Makespan): 19
T1 kullanim         : %89.474
T2 kullanim         : %94.737
T3 kullanim         : %78.947
T4 kullanim         : %78.947
Genel kullanim     : %85.526
```

## Örnek sonuçlar

Depodaki `gorevler.txt` (16 görev) ile:

| Algoritma | Makespan | Ort. bekleme | Genel kullanım |
|---|---|---|---|
| Shortest Job | 21 | 3.875 | %77.381 |
| Priority | 22 | 4.438 | %73.864 |
| Round Robin (quantum 4) | 20 | 5.875 | %81.250 |
| Özgün algoritma | 19 | 4.938 | %85.526 |
