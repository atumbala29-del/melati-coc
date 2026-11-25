MELATI DASHBOARD 2.0 - MIDNIGHT GOLD COMPACT
Release: 2026-11-12

Sumber: Melati_Dashboard_2.0_Midnight_Gold_Compile_Fix_20261112_FullSource.zip

TUJUAN
Memadatkan Dashboard tanpa mengubah mode bot, penyimpanan profil,
Wall Counter, Upgrade More, atau pola warna Midnight Gold.

PERUBAHAN
- Dashboard header dipadatkan menjadi satu judul + status runtime.
- Jarak luar dan antar panel diperkecil.
- Tinggi kartu statistik dan font angka dikurangi.
- Tombol Start/Stop/Attack menjadi 28 px.
- Tombol mode operasi menjadi 29 px.
- Header seksi hanya satu baris; keterangan tersedia sebagai tooltip.
- Kartu upgrade dipadatkan; catatan duplikat dihilangkan.
- Advanced Settings tetap tertutup secara default, dan tetap dapat dibuka.
- Kontrol dan data profil tetap identik.
- Jendela bawaan tetap 740 x 520, minimum 720 x 520.
- Theme.h tetap dipecah menjadi lima string QSS berukuran < 4000 byte
  untuk mencegah error MSVC C2026.

PERLU DIPERHATIKAN
Jika Remember Window Position aktif, ukuran jendela yang sebelumnya
disimpan masih bisa membuat Melati terbuka tinggi. Ubah ukuran
jendela secara manual saat fitur tersebut aktif untuk menyimpan
ukuran compact yang diinginkan.

INSTALASI
1. Tutup Melati dan backup D:\Melati COC.
2. Ekstrak ZIP dan overwrite D:\Melati COC.
3. Jalankan BUILD_DEVELOPER_OFFLINE.bat.
4. Folder data tidak disertakan.

VALIDASI
- Tes portabel di tests/test_*.py: PASS (di lingkungan Linux).
- Build MSVC/Qt Windows: belum diuji, Qt6 tidak tersedia.
