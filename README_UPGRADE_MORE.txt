MELATI v1.0.0 DEVELOPER OFFLINE
WALL FLOW + DYNAMIC PRICE TRACKING - 10 November 2026

BUILD DI PC
1. Tutup MelatiDeveloper.exe.
2. Ekstrak seluruh isi ZIP ke D:\Melati COC, timpa source yang sama.
3. Pertahankan folder data, tesseract, dan tools\vcpkg yang sudah ada.
4. Jalankan BUILD_DEVELOPER_OFFLINE.bat.
5. Buka D:\Final Bot Developer\MelatiDeveloper.exe.

Paket ini berisi source lengkap, CMake, logo, skrip PowerShell, BAT, dan tes.
Dependensi Windows tetap menggunakan Visual Studio/Qt/OpenCV pada PC Anda.
APPLY_AND_BUILD.bat adalah build PUBLIC; gunakan BUILD_DEVELOPER_OFFLINE.bat
untuk edisi pribadi tanpa lisensi/server.

WALL FLOW
Urutan default sekarang:
  CHECK_WORKER
  CLICK_ROLE builder (wajib)
  WAIT 0.2 s
  SCROLL sampai wall_item ditemukan (batas 10 scroll)
  CLICK_ROLE wall_item (wajib, tepat satu klik)
  WAIT 0.35 s
  CLICK_ROLE close_popup (opsional)
  WAIT 0.35 s
  [setelah flow selesai, jalankan upgrade Wall]

Berlaku untuk mode satu per satu dan Upgrade Multiple Walls.
Pemilihan Wall tidak lagi tersembunyi di luar editor. Mode satu per satu tidak
membuka Builder kembali setelah panel ditutup. Close Popup memakai aset role
close_popup dari System Roles. Pencarian role dibatasi tiga percobaan.

Tools > Wall Flow: setiap langkah tetap bisa diedit/dipindah/dihapus.
Dialog CLICK_ROLE menyediakan 'Lewati jika tombol tidak terlihat'.
Close Popup yang tidak terlihat atau belum diset boleh dilewati jika opsional.
Kegagalan screenshot/ADB dan kegagalan memilih Wall menghentikan upgrade.
CHECK_WORKER dan satu CLICK_ROLE wall_item wajib pada flow yang tidak kosong.
Langkah close_popup bisa dibuat wajib dengan menonaktifkan opsi lewati.

Migrasi flow lama versi 1/2 mempertahankan jalur scroll dan metadata, lalu
menambahkan pemilihan Wall serta penutupan popup sesudahnya. Flow yang sudah
memiliki langkah tersebut tidak mendapat duplikat. Flow kosong tetap kosong.
Migrasi dibaca di memori; edit melalui UI menyimpan format versi 3 secara atomik.
Pengaturan Wall Flow tetap global untuk semua profil.

HARGA GOLD / ELIXIR
- Tombol ditemukan ulang dari frame terbaru setelah Add/Remove dan sebelum
  klik upgrade. Koordinat dari awal tidak lagi dikunci sepanjang siklus.
- Crop harga relatif terhadap tombol. Pergeseran tombol menggeser crop.
- Identitas Gold/Elixir berasal dari template dan ikon resource; tidak lagi
  mengharuskan pasangan ada pada koordinat/baris yang sama seperti sebelumnya.
- Gold, Elixir, dan Add Wall diperiksa dari satu screenshot per pembacaan.
- Harga merah = RED; putih terbaca = ACTIVE; kosong/tidak jelas = UNKNOWN.
- UNKNOWN menghentikan upgrade, baik pada mode AUTO maupun MANUAL.
- Template matching mengabaikan area harga yang bisa berubah dan menghormati
  confidence aset. Tidak ada lagi pengurangan confidence tersembunyi sebesar .18.
- Log diringkas menjadi hasil awal, satu hasil per Add/Remove, dan klik upgrade.
  Posisi, persentase merah/putih, serta status aktual ditampilkan.
- Batas Add/Remove/putaran dan prioritas resource tetap mengikuti profil.

ATUR AREA DAN WARNA
1. Stop bot; buka Upgrade More di game sampai tombol Gold/Elixir terlihat.
2. Tools > Otomasi > Upgrade More.
3. Pilih area warna untuk masing-masing resource; crop angka harga di dalam
   tombol, tanpa ikon resource, hammer, atau tulisan Upgrade.
4. Tes deteksi menampilkan status dan gambar: kotak hijau menunjukkan area
   yang benar-benar dibaca, beserta pembesaran crop harga.
5. 'Pengaturan warna' menampilkan batas merah/putih dan toleransi HSV.
   'Reset warna' mengembalikan nilai default dalam draft.
6. Tekan Simpan di atas halaman Otomasi untuk menerapkan ke profil aktif.

Crop yang lama tetap dipakai; tidak wajib dibuat ulang jika sudah tepat.
'Otomatis' menghapus crop manual resource tersebut. AUTO masih menggunakan
perkiraan area di bagian atas tombol berdasarkan ikon resource; gunakan crop
manual untuk layout harga yang berbeda. Klasifikasi memakai warna/bentuk kecil
teks, bukan OCR nominal harga. Preview membantu memeriksa pilihan area.
Pencarian ikon resource dan aturan bentuk teks masih memiliki default teknis.

KUNCI KONFIGURASI
automation.upgrade_more_gold_cost_rect = [x,y,width,height]
automation.upgrade_more_elixir_cost_rect = [x,y,width,height]
Rasio 0..1 relatif terhadap batas tombol yang ditemukan.

Default warna per profil:
  price_red_percent       4.0   minimum persentase piksel teks merah
  price_white_percent     1.2   minimum persentase piksel teks putih
  price_red_hue           14    toleransi di kedua ujung hue OpenCV 0..179
  price_red_saturation    75    minimum saturasi merah 0..255
  price_red_value         85    minimum kecerahan merah 0..255
  price_white_saturation  70    maksimum saturasi putih 0..255
  price_white_value       190   minimum kecerahan putih 0..255

VALIDASI
Build native aplikasi dan dua executable tes berhasil pada Linux:
GCC 13.3, Qt 6.4.2, OpenCV 4.6, Developer Offline ON, lisensi OFF.
85 pemeriksaan scroll/Wall Flow dan 145 pemeriksaan otomasi/vision/UI lulus.
Kasus harga memakai potongan tombol dari screenshot pengguna, disusun ulang
untuk menguji perpindahan, warna merah, area kosong, dan perubahan resolusi.
Windows/MSVC, BAT/PowerShell, dan gameplay MEmu belum dijalankan di sesi ini.
Rincian dan cara mengulang tes: VERIFICATION_WALL_PRICE.txt.
