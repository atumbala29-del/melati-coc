MELATI v1.0.0 - COMPACT DESKTOP
Revisi antarmuka: 10 September 2026

CARA UPDATE
1. Tutup Melati.
2. Ekstrak seluruh isi ZIP langsung ke D:\Melati COC.
   CMakeLists.txt dan APPLY_AND_BUILD.bat harus langsung berada di folder itu.
3. Pilih Replace/Overwrite untuk source dengan nama yang sama.
4. Pertahankan folder data, tools, tesseract, logo.png, dan logo.ico yang sudah ada.
5. Jalankan D:\Melati COC\APPLY_AND_BUILD.bat.
6. Hasil: D:\Final Bot\Melati.exe.

Paket ini memuat source C++/Qt lengkap, resource UI, CMake, dan script build.
Gunakan pada workspace Melati yang sebelumnya sudah dapat melakukan build.
SDK Visual Studio/Qt/vcpkg, Tesseract, profil, dan template tetap memakai file
pengguna. ZIP tidak membawa folder data atau license cache.

TAMPILAN DESKTOP
- Ukuran awal 740 x 520; minimum 720 x 520 (unit logis Qt).
- Toolbar profil dan bahasa, lima tab navigasi, status bar di bawah.
- Dashboard berisi kontrol bot, pilihan mode, toggle, dan ringkasan lisensi.
- Judul besar, kartu promosi, dan sidebar lebar dihilangkan dari shell.
- Pengaturan koneksi, loot, wall, dan battle berada pada satu halaman.
- Lineup memakai satu baris per item: gambar, aset, skill/delay, jumlah, urutan.
- Tools memakai pemilih bagian untuk mengakses sepuluh halaman yang tersedia.
- Aset Visual memakai daftar bertingkat per kategori dan panel detail di kanan.
- Pencarian serta filter kategori tersedia di atas daftar.
- Panel detail menampilkan gambar, kategori, role, confidence, resolusi, dan
  tombol Test, Varian baru, Capture ulang, Hapus.
- Form capture/editor flow dapat dilipat agar daftar tetap mendapat ruang.
- Warna charcoal, aksen biru, toggle teal, dan tombol stop/hapus merah.
- Indonesia/English tersedia; bahasa dan profil mengikuti mekanisme sebelumnya.
- Waktu lisensi ditampilkan dalam WIB.

NAVIGASI
Dashboard | Pengaturan | Lineup | Tools | Log
Ctrl+1 sampai Ctrl+5 berpindah halaman.

Pemilih Bagian di Tools:
Aset Visual, Peran Sistem, Flow Biasa, Flow Rank, Flow Battle, Flow Kustom,
Event, Recovery, Resolusi, Diagnostik.

Pilih profil lalu klik Muat. Simpan menulis profil. Tombol tiga titik memuat
aksi profil baru dan hapus. Aksi profil/bahasa terkunci saat runtime berjalan.
Klik kategori aset untuk melipat/membukanya; klik nama aset untuk melihat detail.
Pada jendela pendek, daftar dan editor yang panjang tetap dapat digulir.

BASELINE
Source src/core dan LicenseManager identik dengan baseline sebelum revamp.
OCR, battle, runtime, flow, recovery, profil, verifikasi, dan timer lisensi tidak
diubah. Builder production tetap mengaktifkan license enforcement dan hardening.
Version publik tetap 1.0.0. BUILD_INFO memakai
UI_REVISION=COMPACT_DESKTOP_2026_09_10.

Ukuran window lama yang besar dimigrasikan sekali ke maksimal 740x520 ketika
Ingat Posisi Window aktif. Titik tengah dipertahankan sejauh batas monitor
mengizinkan. Ukuran yang disimpan setelah revisi ini dihormati pada pembukaan berikutnya.

PREVIEW DAN VERIFIKASI
Folder preview berisi screenshot Qt dengan data contoh yang terpisah dari data
pengguna. Gambar huruf pada contoh adalah placeholder; EXE memakai gambar aset
pengguna yang sudah ada. Rincian uji ada di STATIC_CHECK_V1.0.0.txt.

Build Windows/MSVC dan bot pada MEmu belum dijalankan di lingkungan pengerjaan
ini. Jalankan APPLY_AND_BUILD.bat untuk menghasilkan EXE Windows pada PC.
