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

## Örnek sonuçlar

Depodaki `gorevler.txt` (16 görev) ile:

| Algoritma | Makespan | Ort. bekleme | Genel kullanım |
|---|---|---|---|
| Shortest Job | 21 | 3.875 | %77.381 |
| Priority | 22 | 4.438 | %73.864 |
| Round Robin (quantum 4) | 20 | 5.875 | %81.250 |
| Özgün algoritma | 19 | 4.938 | %85.526 |
