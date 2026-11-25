MELATI DEVELOPER OFFLINE - WALL PRICE RESOURCE IDENTITY FIX
10 November 2026

MASALAH
Log: GOLD ACTIVE @(922,558), ELIXIR NOT_FOUND, ADD --.
Dalam layar sebelumnya, Gold ada di sekitar (783,558) dan Elixir di (924,557).
Tombol Gold dan Elixir memakai gambar hammer dan bidang yang sangat mirip.
Pencarian berurutan Gold -> Elixir dapat menandai tombol Elixir sebagai Gold,
kemudian mengecualikan lokasi tersebut dari deteksi Elixir.
Posisi tombol tidak diasumsikan tetap; angka koordinat di atas hanya contoh log.

PERBAIKAN
1. Cek warna ikon resource: Gold harus memiliki blok kuning yang dominan,
   Elixir harus memiliki blok ungu yang dominan. Piksel warna dekoratif
   yang sangat sedikit tidak lagi diterima sebagai ikon resource.
2. Gold dan Elixir dideteksi secara independen pada screenshot yang sama.
3. Jika kedua pencarian menunjuk tombol yang sama, identitas dengan bukti ikon
   lebih kuat dipertahankan dan lainnya dicari ulang di lokasi berbeda.
4. Kedua tombol harus teridentifikasi dan tidak tumpang tindih sebelum harga
   dianggap valid. Harga UNKNOWN pada satu tombol tetap tidak membatalkan
   tombol lain yang jelas ACTIVE; NOT_FOUND bukan harga UNKNOWN.
5. Jika validasi identitas tombol gagal, bot tidak melakukan pembayaran.
   Screenshot terakhir disimpan sementara untuk debugging di:
   %TEMP%\Melati\WallPriceDiagnostics\wall_price_*.png
   Maksimal 10 screenshot terakhir disimpan.

DIPERTAHANKAN
- MEmu native Zoom Out dan pengaturan jeda
- Dashboard Wall Counter satu angka
- Wall schedule berdasarkan N attack
- Add Wall merah -> bayar resource yang masih ACTIVE
- Worker CHECK_WORKER, OCR, posisi scroll dan flow sebelumnya
- Data profil tidak dibundel dan tidak ditimpa

VALIDASI
Fixture template Gold dan Elixir (normal dan 2x) lulus pemeriksaan
warna ikon: Gold tidak boleh diklasifikasikan Elixir dan sebaliknya.
Tes regresi C++ ditambahkan untuk pencocokan tombol independen.
Build Windows/Qt6 dan uji perangkat MEmu harus dijalankan di PC pengguna.

INSTALASI
Ekstrak seluruh source ke D:\Melati COC (overwrite source sebelumnya).
Jalankan BUILD_DEVELOPER_OFFLINE.bat.
