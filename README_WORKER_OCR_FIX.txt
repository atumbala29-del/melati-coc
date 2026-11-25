MELATI v1.0.0 DEVELOPER OFFLINE - PERBAIKAN OCR PEKERJA
2 November 2026 - revisi COUNTER_2026_11_02_R2

KASUS 5/5
Pada gambar laporan, counter memang 5/5: lima builder tersedia dari lima.
Pesan lama "Keyakinan OCR penghitung rendah (0: 5/5)" berarti teks OCR adalah
5/5 tetapi skor keyakinannya 0. Angka 0 pada pesan itu bukan jumlah builder.

PERBAIKAN
- Bersihkan bayangan dan fragmen kecil di luar baris angka.
- Tentukan latar terang/gelap dari tepi crop.
- Normalkan tinggi karakter, menggantikan pembesaran tetap 4x.
- Gunakan OCR satu baris untuk pecahan tersedia/total pada kedua preprocessing.
- Tetap SATU screenshot, dua preprocessing, dengan ambang confidence 60/100.
- Kedua hasil harus valid dan sepakat. 0/5 atau 0/6 tetap tidak mengizinkan
  upgrade. Hasil kosong, konflik, atau tidak jelas juga dilewati.
- Pesan confidence rendah kini menuliskan teks dan "skor .../100" secara jelas,
  dengan terjemahan Indonesia/English.

MEMASANG
1. Tutup MelatiDeveloper.exe.
2. Ekstrak seluruh paket source ke D:\Melati COC dan overwrite source.
   Pertahankan folder data, dependency, dan aset yang sudah ada.
3. Jalankan BUILD_DEVELOPER_OFFLINE.bat.
4. Buka D:\Final Bot Developer\MelatiDeveloper.exe.
   BUILD_INFO.txt memuat WORKER_OCR_REVISION=COUNTER_2026_11_02_R2.

Pengaturan indikator dan target lama tetap dipakai. Pada Tools > Automation
> Workers, Counter area harus hanya memuat 5/5, termasuk garis miring.
Jangan ikutkan 1/2 di sebelahnya atau gambar ikon builder. Aset Builder Button
tetap menjadi penanda posisi; area angka disetel terpisah. Test indicator
menampilkan "5/5 - Ready" (pemisah visual berupa titik tengah) bila terbaca.

VALIDASI
- Build native Qt/OpenCV berhasil.
- 121 pemeriksaan otomasi dan 61 pemeriksaan scroll lulus.
- Crop 5/5 dari gambar laporan terbaca tepat pada ukuran asli dan 2x,
  masing-masing dengan dan tanpa padding tambahan.
- Counter sintetis 0/5, 0/6, 1/6, 6/6, 2/5, dan 5/5 juga diuji, termasuk
  angka terang miring di atas latar gelap.
- Crop tanpa garis miring atau berisi dua counter tidak mengizinkan upgrade.
- Build Windows/MEmu dan semua kemungkinan font/resolusi game belum diuji.

Source lengkap dan BAT disertakan. EXE Windows tetap dibuild di PC pengguna.
Pengaturan fitur upgrade lainnya dijelaskan di README_AUTOMATION.txt.
