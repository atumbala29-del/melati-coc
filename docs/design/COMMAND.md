# Melati · Command

Tema Command menempatkan status, navigasi, kontrol profil, bahasa dan pilihan tema di sebelah kiri. Dashboard menampilkan informasi lisensi dan sesi di atas, diikuti kontrol bot, mode operasi, target upgrade dan pengaturan tambahan.

![Dashboard Command dalam bahasa Inggris](../../preview/command_20261213/dashboard.png)

## Menggunakan tema

- Instalasi baru dan konfigurasi lama yang belum menyimpan tema membuka Command. Aplikasi mempertahankan pilihan Orbit atau Teal Gold yang sudah tersimpan.
- Saat bot berhenti, pemilih tema tersedia di bagian bawah sidebar Command, di atas bahasa pada Teal Gold, atau di kanan bawah Orbit. Perubahan langsung berlaku untuk semua profil.
- Bahasa dan tema disimpan bersama di `data/global/ui_settings.json`. Nilai tema yang didukung adalah `command`, `orbit` dan `teal_gold`.
- Tombol Ctrl+1 hingga Ctrl+6 membuka enam halaman sesuai urutan navigasi. Di jendela sempit, panel Dashboard tersusun vertikal dan sidebar dapat digulir sendiri.

![Dashboard bahasa Indonesia pada ukuran standar 1024 × 740](../../preview/command_20261213/dashboard_id.png)

## Halaman dan pengaturan

| Konfigurasi | Lineup |
|---|---|
| ![Koneksi emulator dan batas sumber daya](../../preview/command_20261213/configuration.png) | ![Lineup dengan jumlah klik Hero dan jeda Spell](../../preview/command_20261213/lineup.png) |
| **Tools** | **Otomasi** |
| ![Pustaka aset pada Tools](../../preview/command_20261213/tools.png) | ![Pengaturan Upgrade More](../../preview/command_20261213/automation.png) |
| **Log** | **Instances** |
| ![Pencarian dan ekspor log](../../preview/command_20261213/log.png) | ![Kontrol dua emulator](../../preview/command_20261213/instances.png) |

### Tampilan ringkas

Pada 740 × 520, kontrol lanjutan tetap terjangkau dengan menggulir halaman. Gambar berikut memperlihatkan bagian bawah Dashboard dan sidebar.

![Kontrol lanjutan pada 740 × 520](../../preview/command_20261213/compact.png)

## Data dan kontrol

- Edisi Developer Offline menampilkan status lokal dan target ADB. Edisi berlisensi menggunakan status, sisa waktu, masa berlaku, ID perangkat dan verifikasi terakhir dari aplikasi.
- Start, Stop dan Attack Now mengikuti status runtime. Pengaturan Setelah Rank aktif ketika mode Rank dipilih. Farm Only menonaktifkan target upgrade tanpa menghapus pengaturannya.
- Wall memakai satu sakelar Upgrade More. Angka Wall menunjukkan total profil. Keterangan saat penunjuk diarahkan ke angka tersebut memuat jumlah untuk sesi berjalan.
- Perubahan tema mempertahankan kontrol Qt yang sama, termasuk pengaturan Hero dan Spell, filter log, pilihan profil yang belum dimuat dan status panel lanjutan. Flow kustom yang tersedia muncul di bawah pengaturan.
- Artwork dekoratif dari referensi disimpan di `src/resources/themes/command/` dan dimuat melalui Qt Resource System. Angka sesi, profil dan kontrol dirender langsung oleh Qt.

## Verifikasi 13 Desember 2026

Kode [778a0dc](https://github.com/atumbala29-del/melati-coc/commit/778a0dc4ad0fe7ccc8f49dc42ba5473d1f6d865a) diuji pada Linux dengan Qt 6.8.2, GCC, OpenCV 4.10.0 dan model OCR Inggris `tessdata_best`. Pratinjau dibuat dari jendela Qt Developer Offline dengan profil dan aset contoh.

| Pemeriksaan | Hasil |
|---|---|
| Antarmuka dan otomasi | 1.735 pemeriksaan lulus |
| Scroll dan Wall Flow | 85 pemeriksaan lulus |
| Parser pembacaan resource | Lulus |
| Lineup | 91.520 kombinasi urutan lulus |
| Skrip Python | 23 dari 23 lulus |
| Tata letak Command | Bahasa Indonesia dan Inggris, 740 × 520, 1024 × 740 dan 1448 × 1051, skala Qt 100%, 125% dan 150% |

Pemeriksaan tata letak mencakup enam halaman, 12 bagian Tools, tab otomasi dan dialog terkait. Tidak ditemukan gulir horizontal pada area yang terlihat dalam skenario uji. Pada 1024 × 740 dan 1448 × 1051, Dashboard dan sidebar muat tanpa gulir vertikal untuk profil contoh.

Perbandingan awal seluruh area aplikasi menghasilkan SSIM luminans 0,658. Pengukuran memakai pratinjau Inggris 1448 × 1051 pada skala 100% dan referensi 1448 × 1086 setelah 35 piksel bilah judul dikeluarkan. Perbandingan ini mencakup perbedaan isi lisensi, angka, status, font, menu dan kontrol. Target 0,98 pada area statis yang disepakati dalam CP-12 masih perlu diuji terpisah.

Pengujian Windows/MSVC, DPI monitor fisik, MEmu dan alur lisensi Public masih terbuka. Pengujian tombol memeriksa sinyal Qt tanpa menjalankan serangan di emulator.
