MELATI v1.0.0 - MEmu Zoom Out Custom Center (16 November 2026)
===================================================================

LANDASAN TEKNIS
- MEmu MEMUC mendukung `memuc zoomout -i <instance>` tetapi tidak menerima argumen X/Y.
  Referensi: https://www.memuplay.com/blog/memucommand-reference-manual.html
- MEmu mendokumentasikan Ctrl + mouse wheel sebagai input multi-touch zoom.
  Referensi: https://www.memuplay.com/blog/how-to-play-multi-touch.html
  dan manual: https://www.memuplay.com/blog/wp-content/uploads/2016/02/MEmu_Manual_January_2016.pdf
- Dua `adb shell input swipe` secara paralel BUKAN gesture multitouch yang dijamin;
  implementasi eksperimen lama dapat menggeser village dan sudah tidak dipakai.

MODE BARU
Tools > Automation > Zoom Out
1. MEmu Native (default): perintah `memuc zoomout`, tanpa koordinat. Dapat berjalan
   saat emulator tidak fokus; metode terdahulu yang stabil tetap dipertahankan.
2. MEmu Ctrl+Wheel (custom): memakai input mouse/keyboard Windows ke MEmu yang
   sesuai dengan instance profil. Akses ini sementara mengambil fokus dan posisi
   kursor host Windows; gunakan hanya saat tidak melakukan input lain di PC.

PENGATURAN
1. Pilih `MEmu Ctrl+Wheel (koordinat custom)`.
2. Klik `Capture CoC & pilih pusat zoom`.
3. Klik lokasi di screenshot CoC. Titik disimpan sebagai X/Y persen (5..95).
4. Klik `Save` pada Automation untuk menyimpan profil.
5. Klik `Tes zoom 1 langkah` ketika bot STOP. Periksa apakah tampilan CoC benar-benar
   zoom out di pusat yang dipilih; tes hanya memverifikasi input terkirim,
   bukan mengonfirmasi perubahan kamera otomatis.
6. Sesuaikan jumlah zoom dan jeda setelah uji berhasil.
7. Untuk kembali ke cara terdahulu gunakan `Reset Zoom default`.

PENGAMAN
- Jendela target diambil dari `memuc listvms` untuk indeks instance tertentu,
  bukan asal jendela aktif/pertama.
- HWND harus valid, terlihat, tidak minimized, dan berjudul MEmu.
- Area game dipilih dari child renderer dengan rasio mendekati layar ADB;
  fallback rasio pada client MEmu hanya digunakan jika cukup cocok.
- Jika tidak dapat menentukan jendela/viewport, input custom TIDAK dikirim.
- Jika Ctrl/Alt atau mouse sedang ditekan, custom zoom dibatalkan.
- Setelah zoom selesai, kursor dan window awal dicoba dikembalikan.
- Metode lama `ADB_PINCH` pada profil otomatis dialihkan ke native.
- Jika penentuan pusat zoom pada build MEmu tertentu tidak cocok, gunakan
  `MEmu Native`; browser/UI Windows atau instalasi MEmu yang berbeda bisa
  memiliki struktur jendela yang berbeda.

BATAS VALIDASI
- Test regresi statis meliputi persistensi profil, mode default, pemilihan
  screenshot, pemetaan instance, input Ctrl+Wheel, serta kedua jalur runtime.
- Qt/MSVC dan MEmu di Windows tidak tersedia di lingkungan build ini.
- Hasil zoom dan akurasi titik pusat belum diverifikasi pada MEmu pengguna.

INSTALASI
Extract overwrite seluruh source ke D:\\Melati COC.
Jalankan BUILD_DEVELOPER_OFFLINE.bat.
Folder `data` pengguna tidak dibawa pada paket ini.
