MELATI v1.0.0 - DEVELOPER OFFLINE

PEMBARUAN WALL FLOW DAN HARGA - 10 November 2026
- Pilih Wall dan Close Popup menjadi langkah editor yang berurutan.
- Gold/Elixir ditemukan ulang sesudah Add/Remove dan sebelum klik upgrade.
- Area harga tidak terbaca menghentikan upgrade; crop/warna bisa diatur.
- Panduan terbaru: README_UPGRADE_MORE.txt.
- Validasi terbaru: VERIFICATION_WALL_PRICE.txt.

PERBAIKAN OCR PEKERJA - 2 November 2026 (R2)
- Counter 5/5 pada gambar laporan kini lolos pembacaan.
- Pembersihan glyph dan normalisasi ukuran menggantikan pembesaran tetap 4x;
  dua preprocessing memakai OCR satu baris, tetap dari satu screenshot.
- Ambang confidence tetap 60/100; hasil 0 atau tidak jelas tetap dilewati.
- Pesan skor OCR dibedakan dari jumlah builder, tersedia Indonesia/English.
- Rebuild memakai BUILD_DEVELOPER_OFFLINE.bat. Panduan: README_WORKER_OCR_FIX.txt.

PEMBARUAN OTOMASI / UPGRADE - 2 November 2026
- Toggle Wall, Building, Hero, Troops per profil di dashboard.
- Tools > Otomasi: indikator Builder dan Riset terpisah, banyak target upgrade,
  urutan langkah, prioritas, timing, dan Event flow bebas.
- CHECK_WORKER wajib: tersedia/total harus terbaca dan tersedia > 0.
- Set indikator terlebih dahulu; Wall juga dilewati jika indikator belum diset.
- Recovery pencarian memakai konfigurasi Recovery; auto-restart dibatasi per sesi.
- Panduan lengkap: README_AUTOMATION.txt.
- Hasil uji dan batas pengujian: VERIFICATION_AUTOMATION.txt.
- Source lengkap, jalankan BUILD_DEVELOPER_OFFLINE.bat pada toolchain PC lama.

PEMBARUAN SCROLL STEP / FLOW WALL - 25 Oktober 2026
- Scroll dapat diatur: posisi awal, arah, panjang, durasi, jeda, dan jumlah.
- Preview screenshot emulator dapat diklik untuk memilih posisi awal.
- Tools > Flow Wall menggantikan scroll pencarian Wall yang hardcode.
- Urutan step dapat ditambah, diedit, dipindah, dan dihapus.
- Target diperiksa sampai setelah scroll terakhir; pengulangan dibatasi.
- Berlaku untuk upgrade Wall satuan dan multiple.
- Source lengkap; build tetap BUILD_DEVELOPER_OFFLINE.bat.
- Panduan: README_SCROLL_WALL.txt. Hasil uji: VERIFICATION_SCROLL_WALL.txt.

PEMBARUAN COMPACT GARDEN - 29 September 2026
- Latar ivory, panel putih/mint, navigasi teal, tombol utama amber, dan toggle
  hijau. Ukuran awal tetap 740x520, minimum 720x520.
- Profil aktif selalu terlihat di status bar, beserta status Dimuat/Tersimpan/
  Gagal simpan. Pilihan dropdown yang belum dimuat diberi penanda amber.
- Simpan selalu menyimpan profil aktif. Untuk pindah profil, pilih lalu Muat.
  Kegagalan autosave tetap ditandai sampai bagian terkait berhasil disimpan.
- Tools > Aset Visual > pilih aset > Edit aset: ubah nama, kategori, role, dan
  confidence. ID, semua file gambar, dan referensi lineup dipertahankan.
  Mengubah kategori tidak mengubah tipe deployment yang tersimpan di lineup lama.
- Setiap varian punya tombol Jadikan utama. Gambar utama sebelumnya tetap
  tersedia sebagai varian. Hapus per gambar dan Delete seluruh aset tetap ada.
  Edit metadata/Jadikan utama tersedia saat bot berhenti.
- Ringkasan sesi menampilkan durasi, jumlah siklus serangan yang mulai, dan
  aksi recovery. Bukan hitungan menang. Recovery menghitung aksi tombol/popup,
  pengembalian foreground, atau restart CoC; bukan tiap scan/retry.
- Durasi dan hitungan berhenti saat bot berhenti, hasil tetap terlihat, lalu
  reset saat sesi baru dimulai. Ringkasan tidak disimpan setelah aplikasi ditutup.
- Ringkasan memakai event runtime dan timer UI satu detik; tidak menambah OCR,
  screenshot, atau koneksi server.
- Semua label baru tersedia dalam Indonesia/English.
- Preview aktual Qt terbaru: preview/garden. Aset MAIN/V1/V2/V3 dan hitungan
  sesi pada preview adalah fixture uji, bukan data/gameplay pengguna.

RIWAYAT: GALERI GAMBAR ASET - 27 September 2026
- Tools > Aset Visual: gambar utama dan seluruh varian ditampilkan di bawah
  tombol Delete/Hapus dalam dua kolom ringkas. Klik thumbnail untuk preview.
- Ikon tempat sampah pada setiap gambar menghapus gambar tersebut setelah
  konfirmasi. Delete/Hapus utama tetap menghapus aset beserta semua gambarnya.
- Jika gambar utama dihapus, varian yang tersisa otomatis menjadi utama.
- Tombol hapus per gambar dinonaktifkan saat tinggal satu gambar. Gunakan
  Delete/Hapus utama untuk menghapus aset terakhir beserta gambarnya.
- ID aset, role, dan referensi lineup tetap sama saat menghapus satu gambar.
- Nama file varian baru memakai ID unik supaya penambahan setelah penghapusan
  tidak menimpa gambar lain.
- Galeri mengikuti scroll panel detail; ukuran minimum tetap 720x520.
- Preview aktual Qt: preview/asset_images (Indonesia, English, window minimum).
  Gambar MAIN/V1/V2/V3 hanya fixture pengujian, bukan aset bot pengguna.

RIWAYAT: PALET NAVY / TEAL - 27 September 2026
- Background navy; panel biru gelap dengan pemisahan warna yang lebih jelas.
- Start/aksi utama biru, pilihan aktif cyan, toggle/status aktif teal.
- Stop/Delete merah; indikator hero amber dan spell violet pada lineup.
- Palet diterapkan ke Dashboard, Settings, Lineup, Tools, Log dan dialog.
- Ukuran window, font, susunan kontrol, dan fungsi Developer Offline sama.
- Build tetap menggunakan BUILD_DEVELOPER_OFFLINE.bat.
- Preview palet: preview/navy_teal. Gambar aset huruf adalah fixture demo,
  bukan template yang dipakai bot. Folder data pengguna tidak disertakan.

Edisi pribadi, berdasarkan Compact Desktop terbaru.

CARA MEMBUAT EXE
1. Tutup MelatiDeveloper.exe jika sedang berjalan.
2. Ekstrak seluruh isi ZIP ke D:\Melati COC, lalu overwrite source.
3. Pertahankan folder data, tools\vcpkg, tesseract, logo.png, dan logo.ico.
4. Jalankan BUILD_DEVELOPER_OFFLINE.bat (bukan APPLY_AND_BUILD.bat).
5. Buka D:\Final Bot Developer\MelatiDeveloper.exe.

Paket ini berisi SOURCE LENGKAP dan script build Windows, bukan EXE siap pakai.
Memakai Visual Studio 2022, Qt, OpenCV, dan Tesseract lokal dari workspace
Melati yang sebelumnya sudah berhasil dibuild. Tidak mengunduh dependency.
Build Windows/MSVC harus dijalankan pada PC pengguna.

PERILAKU DEVELOPER
- Langsung masuk aplikasi; tidak ada form License Key.
- Tidak membuat/membaca cache lisensi, HWID binding, expiry, heartbeat,
  atau validasi/update policy ke server lisensi.
- Modul LicenseManager/LicenseDialog serta dependency Qt Network/libsodium
  tidak disertakan dalam target Developer Offline.
- Nama aplikasi: Melati v1.0.0 - Developer Offline.
- Dashboard dan status bar menandai edisi Developer Offline; tidak menampilkan
  status UNLICENSED, expiry, atau countdown palsu.
- Bot, OCR lokal, flow, recovery, aset, profil, dan Indonesia/English tetap ada.
- ADB tetap terhubung lokal ke emulator di 127.0.0.1. CoC di emulator tetap
  membutuhkan internet untuk bermain. Yang offline adalah aplikasi Melati
  beserta aksesnya: tidak memerlukan server lisensi.
- Build tetap Release teroptimasi dengan compiler/linker hardening.

DATA DAN BUILD ULANG
Output developer terpisah dari D:\Final Bot (versi public).
Urutan sumber data:
1. D:\Final Bot Developer\data, jika sudah ada;
2. D:\Final Bot\data, untuk build pertama;
3. D:\Melati COC\data, jika folder data public tidak tersedia.
Data disalin, bukan dipindah. Cache lisensi dan file lock tidak disalin.
Jika folder data terpilih tidak lengkap, builder berhenti dengan pesan error.
Tutup aplikasi asal saat menyalin agar data tidak berubah di tengah proses.
Perubahan profil developer berikutnya disimpan dalam folder developer sendiri.

Paket baru diverifikasi di folder staging sebelum mengganti output.
Output sebelumnya disimpan sebagai Final Bot Developer.previous_<waktu>.
Backup dapat dihapus setelah data dan EXE baru dipastikan benar.
Builder tidak mematikan proses secara paksa dan tidak menghapus data public.
Log ada di D:\Melati COC\logs\developer\<waktu>.
Cache kompilasi untuk run yang berhasil dihapus otomatis. Jika gagal,
cache/staging dipertahankan untuk diagnosis.
BUILD_INFO.txt menampilkan RELEASE_CHANNEL=DEVELOPER_OFFLINE dan
LICENSE_ENFORCEMENT=OFF. SHA256SUMS.txt dibuat saat packaging; file data yang
berubah setelah penggunaan memang akan memiliki hash berbeda.

VERSI PUBLIC
APPLY_AND_BUILD.bat dan BUILD_SHARE_ONLY.bat tetap menghasilkan edisi public
berlisensi di D:\Final Bot\Melati.exe. Pilih BUILD_DEVELOPER_OFFLINE.bat
untuk edisi pribadi ini. Tidak ada toggle di profil/JSON untuk mengubah edisi.

PENGATURAN BUILD OPSIONAL
Jika lokasi SDK berbeda, set environment variable sebelum menjalankan BAT:
MELATI_VCVARS           path vcvarsall.bat VS2022
MELATI_CMAKE            path cmake.exe
MELATI_QT               root Qt msvc2022_64
MELATI_VCPKG            root vcpkg dengan x64-windows-v143 yang sudah terpasang
MELATI_DEVELOPER_OUTPUT folder output developer di luar folder source/public
Default mengikuti lokasi SDK workspace Melati sebelumnya.

CMake setara memakai direktori build baru:
  -DMELATI_DEVELOPER_OFFLINE=ON
  -DMELATI_LICENSE_ENFORCEMENT=OFF
  -DMELATI_HARDENED_RELEASE=ON
Jika Developer dan License Enforcement sama-sama ON, configure gagal untuk
mencegah hasil build yang ambigu. Public builder menyetel Developer=OFF.

Lihat VERIFICATION_DEVELOPER.txt untuk hasil pemeriksaan dan batas uji.
