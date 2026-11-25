MELATI v1.0.0 - DEVELOPER OFFLINE
Otomasi, indikator pekerja, dan target upgrade
2 November 2026

PERBAIKAN OCR PEKERJA - 2 November 2026 (R2)
- Counter 5/5 pada gambar laporan kini lolos pembacaan.
- Pembersihan glyph dan normalisasi ukuran menggantikan pembesaran tetap 4x;
  dua preprocessing memakai OCR satu baris, tetap dari satu screenshot.
- Ambang confidence tetap 60/100; hasil 0 atau tidak jelas tetap dilewati.
- Pesan skor OCR dibedakan dari jumlah builder, tersedia Indonesia/English.
- Rebuild memakai BUILD_DEVELOPER_OFFLINE.bat. Panduan: README_WORKER_OCR_FIX.txt.

BUILD DAN PEMAKAIAN AWAL
1. Tutup MelatiDeveloper.exe.
2. Ekstrak seluruh source ke D:\Melati COC dan overwrite source lama.
   Pertahankan data, tools\vcpkg, tesseract, logo.png, dan logo.ico yang ada.
3. Jalankan BUILD_DEVELOPER_OFFLINE.bat memakai toolchain PC sebelumnya.
4. Buka D:\Final Bot Developer\MelatiDeveloper.exe.
5. Pilih profil lalu Muat. Atur indikator di Tools > Otomasi > Pekerja.
6. Atur target/flow, tekan Simpan, kemudian aktifkan toggle di dashboard.

Paket berisi SOURCE LENGKAP dan BAT, bukan EXE Windows siap pakai.
Builder tetap memakai Visual Studio 2022, Qt, OpenCV, dan Tesseract lokal.
Output/data Developer terpisah dari edisi public. Builder membuat backup
output sebelumnya. Rincian lokasi dan opsi SDK: README_DEVELOPER.txt.

DASHBOARD
Bagian Upgrade otomatis menyediakan Wall, Building, Hero, dan Troops.
Semua pilihan tersimpan per profil. Building/Hero/Troops awalnya OFF;
Wall awalnya ON agar pilihan upgrade Wall lama tetap terjaga.

Upgrade berjalan pada mode Upgrade + Farm, termasuk setelah mode Rank
beralih ke Upgrade + Farm sesuai pilihan After Rank. Farm Only melewati
upgrade. Upgrade Multiple Walls tetap menentukan cara meng-upgrade Wall;
toggle Wall menentukan apakah upgrade Wall diizinkan.

DUA INDIKATOR PEKERJA
- Builder: dipakai Wall, Building, dan Hero.
- Riset: dipakai Troops; wajib menggunakan ID aset berbeda dari Builder.

Untuk masing-masing indikator:
1. Buka layar emulator yang menampilkan indikatornya.
2. Di Aset Visual, capture ikon stabil di dekat angka pekerja sebagai aset.
   Jangan jadikan seluruh angka 6/6 sebagai template tunggal; angkanya akan
   berubah ketika pekerja dipakai. Nama aset bebas, kategori UI disarankan.
3. Buka Otomasi > Pekerja dan pilih aset ikon yang sesuai.
4. Tekan Area angka. Crop HANYA angka tersedia/total, termasuk garis miring.
   Contoh: 6/6, 1/6, 0/5, 2/5, 5/5. Hindari ikon/teks lain di dalam crop.
5. Tekan Tes indikator dan cocokkan hasilnya dengan layar emulator.
6. Tekan Simpan pada halaman Otomasi.

Angka kiri adalah pekerja tersedia. Nilai kiri harus lebih dari 0.
0/5 dan 0/6 valid tetapi upgrade dilewati. Ikon hilang, crop keluar layar,
OCR gagal, angka tidak masuk akal, atau pembacaan tidak sepakat juga dilewati.
Tes indikator hanya membaca screenshot/OCR, tidak menekan tombol upgrade.

Posisi crop disimpan relatif terhadap pusat ikon dan ukuran screenshot.
Saat resolusi/tata letak berubah, tes ulang; crop ulang bila posisi tidak pas.
Varian ikon pada resolusi lain dapat ditambahkan ke aset yang sama.
Mengganti aset indikator menghapus area angka draft agar tidak memakai crop
lama yang salah. Pilih ulang area dan Simpan.

Pemeriksaan memakai SATU screenshot dengan dua hasil preprocessing OCR
(grayscale dan biner). Ini bukan pengambilan dua frame. Angka tidak dicache
untuk target berikutnya. Kedua hasil wajib sepakat dan lolos ambang confidence.
Indikator yang belum dikonfigurasi akan melewati upgrade, termasuk Wall.

TARGET BUILDING / HERO / TROOPS
Tools > Otomasi > Target:
- Pilih kategori lalu Tambah target. Setiap kategori dapat berisi banyak target.
- Pilih aset target dari Aset Visual. Semua varian gambar aset ikut digunakan.
- Nama target bebas. Referensi memakai ID aset, bukan nama seperti "wall".
- Aktif/nonaktif di dialog berlaku untuk satu target.
- Panah atas/bawah mengatur prioritas target dalam kategori tersebut.
- Edit atau klik dua kali untuk mengubah target dan langkahnya.
- Hapus menghapus target dari rencana; aset gambarnya tetap ada di Aset Visual.
- Simpan di dialog memperbarui draft. Tekan Simpan di halaman Otomasi untuk
  menyimpan seluruh perubahan ke profil aktif.

FLOW TARGET
Urutan wajib:
  CHECK_WORKER -> SELECT_TARGET -> CONFIRM_UPGRADE -> VERIFY_STARTED
Langkah navigasi, WAIT, dan SCROLL boleh disisipkan sesuai kebutuhan.

CHECK_WORKER     Baca Builder, atau Riset untuk kategori Troops. Wajib > 0.
SELECT_TARGET    Deteksi lalu klik aset target pada baris yang sedang dijalankan.
CLICK_ASSET      Deteksi lalu klik aset tertentu, misalnya tombol Upgrade.
CLICK_ROLE       Deteksi lalu klik aset yang terkait system role.
WAIT            Jeda dalam detik, dapat dihentikan dengan Stop.
SCROLL          Posisi, arah, panjang, durasi, jeda, dan batas scroll.
CONFIRM_UPGRADE  Klik aset konfirmasi satu kali.
VERIFY_STARTED  Tunggu aset penanda upgrade mulai, dengan timeout yang diatur.
ADB_BACK        Kembali memakai tombol Back Android.

Contoh Building/Hero bila indikator builder terlihat di Home:
  CHECK_WORKER
  CLICK_ROLE builder               (bila target berada di daftar builder)
  WAIT 0.5
  SCROLL                          (bila diperlukan)
  SELECT_TARGET
  WAIT 0.5
  CLICK_ASSET <tombol upgrade>
  WAIT 0.5
  CONFIRM_UPGRADE <tombol konfirmasi>
  VERIFY_STARTED <indikator mulai/busy baru>, timeout 10 detik
  ADB_BACK
  WAIT 0.5

Contoh Troops bila indikator riset berada di dalam Laboratory:
  CLICK_ASSET <Laboratory>
  WAIT 0.5
  CLICK_ASSET <tombol Research>
  WAIT 0.5
  CHECK_WORKER
  SCROLL                          (bila diperlukan)
  SELECT_TARGET
  WAIT 0.5
  CLICK_ASSET <tombol upgrade>      (sesuaikan layar game)
  CONFIRM_UPGRADE <tombol konfirmasi>
  VERIFY_STARTED <indikator riset mulai/busy baru>, timeout 10 detik
  ADB_BACK
  WAIT 0.5

Contoh adalah susunan awal, bukan flow siap pakai untuk semua tampilan game.
Sesuaikan navigasi dan jumlah Back dengan layar yang benar-benar ditampilkan.
Pastikan tahap setelah VERIFY_STARTED hanya berisi langkah kembali ke Home.
Tahap ini juga dipakai untuk keluar dari menu ketika CHECK_WORKER menghasilkan
0/tidak terbaca. Attack Button harus kembali terlihat sebelum target berikutnya.

Pilih penanda VERIFY_STARTED yang baru muncul SETELAH konfirmasi, misalnya
ikon status busy yang khas. Jangan gunakan tombol upgrade/konfirmasi atau
indikator yang sudah terlihat sebelumnya. Penanda yang sudah ada sebelum
konfirmasi ditolak, agar tidak melaporkan keberhasilan palsu.

Jika konfirmasi sudah dikirim tetapi hasilnya tidak dapat dipastikan, siklus
upgrade dihentikan tanpa mengirim konfirmasi ulang. Setiap target dicoba
sekali per siklus; target berikutnya memakai pemeriksaan pekerja yang baru.
Semua langkah upgrade wajib berhasil. Tidak ada langkah opsional pada flow
upgrade. Maksimum 100 langkah; hanya WAIT boleh berada antara konfirmasi
dan verifikasi. Pilih aset konfirmasi upgrade biasa sesuai tujuan pengguna.

WALL
Tools > Flow Wall tetap menjadi editor persiapan Wall. Flow bawaan kini:
  CHECK_WORKER -> CLICK_ROLE builder -> WAIT -> SCROLL
  -> CLICK_ROLE wall_item -> WAIT -> CLICK_ROLE close_popup (opsional) -> WAIT
Setelah itu runtime menjalankan upgrade Wall. Pemilihan Wall dilakukan sekali
di flow. Rincian terbaru: README_UPGRADE_MORE.txt.
Flow lama yang tidak kosong mendapat CHECK_WORKER di awal saat dimuat.
Flow kosong tetap berarti nonaktif. Flow tidak kosong wajib memiliki checkpoint.
Wall Flow tersimpan global; indikator pekerjanya berasal dari profil aktif.
Rincian editor scroll: README_SCROLL_WALL.txt.

TIMING DAN BATAS
Tools > Otomasi > Timing mengatur:
- Zoom otomatis sebelum Attack dan jumlah zoom. Step ZOOM_OUT eksplisit
  pada flow tetap berjalan meskipun zoom otomatis dimatikan.
- Jeda Next Enemy, Return Home, istirahat, dan tunggu buka game.
- Batas auto-restart per sesi Start serta jedanya. Default 3 restart;
  nilai 0 mematikan restart otomatis. Setelah habis, runtime berhenti.
- Timer Forward Rank dan skill hero bawaan/legacy.
- Prioritas Gold/Elixir, batas upgrade beruntun, Add/Remove Wall,
  putaran Wall, dan jeda aksi Wall.
- Batas percobaan target upgrade pada satu siklus.
- Urutan kategori Building, Hero, Troops, dan Wall dengan Naik/Turun.

Recovery pencarian memakai daftar yang diatur pada Tools > Recovery.
Batas retry Home Flow tetap 3; setelah itu masuk recovery yang sudah tersedia.
Batas internal, rentang input, dan checkpoint keselamatan tetap dipertahankan;
tidak semua konstanta teknis dijadikan kontrol UI.
Ketika batas Add Wall tercapai, pilihan yang masih terjangkau di-upgrade;
runtime tidak mengulang daftar Builder hanya karena batas Add tercapai.

EVENT
Tools > Otomasi > Event menggantikan rangkaian lima role yang sebelumnya tetap.
Profil lama mendapat lima role event_step_1..5 beserta jedanya sebagai default.
Langkah dapat ditambah, diubah, dipindah, atau dihapus, sampai 100 langkah.
CLICK_ASSET, CLICK_ROLE, WAIT, SCROLL, dan ADB_BACK tersedia.
Event dapat memiliki langkah opsional. Kegagalan langkah wajib menghentikan
Event tersebut. Flow kosong berarti tidak ada aksi Event.
Aktifkan Event After Home di dashboard agar Event dijalankan setelah kembali.

PENYIMPANAN DAN BATAS UJI
Target, indikator, timing, dan Event disimpan dalam konfigurasi profil.
Perubahan tidak menghapus pengaturan profil lama yang tidak terkait.
Selama bot berjalan, editor dan toggle upgrade dikunci sampai Stop.

Source telah dikompilasi dan diuji dengan Qt/OpenCV native Linux. Pembacaan
Tesseract diuji pada gambar sintetis, bukan screenshot akun/game pengguna.
UI diuji pada skala 100%/150%. Build Windows/MSVC/BAT dan upgrade langsung
melalui MEmu belum dijalankan di lingkungan pengujian ini.
Lihat VERIFICATION_AUTOMATION.txt untuk cakupan dan hasil uji.
