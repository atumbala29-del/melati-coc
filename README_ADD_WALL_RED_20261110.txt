MELATI v1.0.0 DEVELOPER OFFLINE - ADD WALL RED FIX - 10 NOV 2026

MASALAH
Tombol Add Wall berubah dari teks putih menjadi merah ketika tidak dapat
menambah Wall lagi, sementara Upgrade Gold dan Elixir masih berwarna putih.
Template matching tombol penuh dapat gagal karena label berubah warna.

PERBAIKAN
- Deteksi posisi Add Wall memakai upper frame + tower icon yang stabil.
- Klasifikasi warna membaca area teks Add Wall, tidak ikon atau bingkai.
- Merah = STOP ADD, lanjut klik Gold/Elixir yang terbaca ACTIVE.
- Putih = boleh Add jika resource masih cukup dan limit belum terlampaui.
- Tidak terbaca = STOP, jangan klik Add atau bayar secara buta.
- Kondisi keduanya merah tetap menjalankan Remove Wall sesuai setting.
- Wall Counter menghitung hanya pilihan yang dikirim pada klik upgrade.

PASANG
1. Tutup Melati Developer. Backup source sebelumnya.
2. Extract overwrite semua source ke D:\Melati COC.
3. Jangan overwrite folder data atau tools\vcpkg milik Anda.
4. Jalankan BUILD_DEVELOPER_OFFLINE.bat.
5. Pastikan aset Add Wall menangkap seluruh tombol termasuk tower dan tulisan.

PENGUJIAN
Dua crop tombol dari screenshot user (merah asli, putih direcolor) ditambahkan
untuk regresi klasifikasi warna, template matching atas tombol, dan fail closed.
Build Windows / gameplay MEmu tetap harus divalidasi di PC user.
