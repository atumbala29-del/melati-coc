MELATI v1.0.0 - SCROLL STEP / FLOW WALL
10 November 2026

BUILD EXE PC
1. Tutup MelatiDeveloper.exe.
2. Ekstrak seluruh isi paket ke D:\Melati COC dan overwrite source.
3. Pertahankan data, tools\vcpkg, tesseract, logo.png, dan logo.ico yang sudah ada.
4. Jalankan BUILD_DEVELOPER_OFFLINE.bat.
5. Hasil: D:\Final Bot Developer\MelatiDeveloper.exe.

Paket berisi source lengkap dan BAT build. EXE Windows dibuild memakai SDK
lokal yang sudah dipakai pada versi sebelumnya. Profil dan aset lama tetap
tersimpan. Data disalin oleh builder; tidak ada data pengguna dalam ZIP ini.

MENGATUR UPGRADE WALL
Buka Tools > Bagian > Flow Wall (English: Wall Flow).
Langkah bawaan yang sekarang terlihat dan dapat diedit:
  01 CHECK_WORKER (Builder tersedia > 0)
  02 CLICK_ROLE builder
  03 WAIT 0.2 detik
  04 SCROLL: X 50%, Y 74%; arah UP; panjang 37%; durasi 500 ms;
     jeda 1200 ms; batas 10 scroll; berhenti saat wall_item terlihat.
  05 CLICK_ROLE wall_item (wajib, 1 klik)
  06 WAIT 0.35 detik
  07 CLICK_ROLE close_popup (opsional)
  08 WAIT 0.35 detik

- Pilih langkah lalu Edit, atau klik dua kali.
- Tambah langkah menyediakan CHECK_WORKER, SCROLL, CLICK_ROLE, dan WAIT.
- Atur aset indikator Builder dan area angkanya di Tools > Otomasi > Pekerja.
- Flow lama mendapat checkpoint, pemilihan Wall dan Close Popup saat dimuat;
  scroll kustom dipertahankan dan flow kosong tetap kosong.
- Flow yang tidak kosong wajib CHECK_WORKER sebelum satu CLICK_ROLE wall_item.
- Close Popup bisa opsional: lewati hanya jika visual tidak terlihat.
  Kegagalan screenshot/ADB menghentikan flow; bukan dianggap popup tidak ada.
- Pengaturan prioritas Gold/Elixir, batas, dan jeda Wall ada di Otomasi > Timing.
- Panah atas/bawah mengubah urutan. Hapus hanya menghapus step terpilih.
- Wall dipilih di langkah yang terlihat, diikuti penutupan popup. Setelah
  seluruh langkah selesai, bot mulai upgrade sesuai pengaturan dashboard.
- Perubahan tersimpan otomatis ke data\global\wall_flow.json.
- Pengaturan ini berlaku untuk semua profil, mengikuti flow global yang ada.
- Flow kosong berarti upgrade Wall dilewati. Reset memulihkan langkah bawaan
  setelah konfirmasi. Editor dikunci ketika bot berjalan.
- Scroll pencarian Wall yang hardcode telah diganti oleh step ini. Tidak ada
  scroll pencarian tambahan di belakang editor.

EDITOR SCROLL
Awal X / Y: persentase lebar / tinggi screenshot emulator.
Arah jari: UP/DOWN/LEFT/RIGHT. UP berarti jari dari bawah ke atas; isi daftar
bergerak ke atas sehingga item di bagian bawah muncul.
Panjang: persentase tinggi untuk UP/DOWN, lebar untuk LEFT/RIGHT.
Durasi: 100-5000 ms; nilai lebih besar membuat gerakan lebih lambat.
Jeda: 0-10000 ms setelah setiap gesture, sebelum memeriksa target.
Jumlah / batas: 1-50. Tanpa target = jumlah gerakan pasti.
Berhenti saat role terlihat: jumlah menjadi batas maksimum. Target diperiksa
sebelum gerakan pertama dan setelah setiap gerakan, termasuk yang terakhir.
Jika tidak ditemukan sampai batas, step gagal. Target harus memiliki aset.

Ambil layar menampilkan screenshot emulator sesuai ADB profil aktif. Klik
preview untuk memilih posisi awal. Titik 1 = awal, titik 2 = akhir. Capture
preview tidak melakukan gesture. Koordinat pixel muncul setelah capture;
nilai tersimpan sebagai persentase sehingga mengikuti resolusi emulator.
Jalur yang keluar layar ditolak sampai posisi/jarak diperbaiki.

FLOW LAIN
SCROLL tersedia pada Flow Biasa, Flow Rank, Flow Battle dan Flow Kustom.
Pilih SCROLL lalu Tambah/Perbarui langkah untuk membuka editor koordinat.
Step tersimpan bisa diedit lewat EDIT dan dipindah lewat panah atas/bawah.
SWIPE_UP / SWIPE_DOWN lama tetap bekerja dengan posisi dan timing lama.
Menyimpan editornya mengubah alias lama menjadi SCROLL eksplisit.
Kebijakan REQUIRED/SKIPPABLE pada Flow Kustom tetap mengikuti pilihan step.

BAT PUBLIC
APPLY_AND_BUILD.bat tetap untuk edisi public berlisensi. Edisi pribadi memakai
BUILD_DEVELOPER_OFFLINE.bat dan tidak memerlukan server lisensi.

VALIDASI
Lihat VERIFICATION_WALL_PRICE.txt untuk validasi terbaru.
VERIFICATION_SCROLL_WALL.txt mencatat pengiriman sebelumnya.
