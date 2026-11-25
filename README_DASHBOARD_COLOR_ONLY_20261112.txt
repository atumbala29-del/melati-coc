MELATI - DASHBOARD 2.0 MIDNIGHT GOLD / COLOR ONLY
================================================

Basis source: Melati_Dashboard_2.0_20261111_FullSource.zip

PERUBAHAN
- Warna aplikasi: navy gelap + gold, mengikuti screenshot referensi.
- Teks utama terang dan teks pendukung abu-biru; tombol terpilih gold.
- Status berjalan hijau, status error dan Stop merah.
- Palet dan ikon disesuaikan agar kontras pada latar gelap.
- Tidak ada perubahan layout, ukuran window, sidebar, navigasi, padding,
  fungsi runtime, Wall Counter, Upgrade More, dan format profil.
- Tidak menambah sidebar; menu horizontal dari Dashboard 2.0 dipertahankan.

FILE CODE YANG BERUBAH
- src/Theme.h                   : warna QPalette dan QSS saja
- src/widgets/Studio.h         : warna ikon
- src/widgets/ToggleSwitch.cpp : warna track switch dan knob
- src/pages/DashboardPage.cpp  : warna ikon Start / Stop
- src/pages/ToolsPage.cpp      : warna satu highlight dalam tree
- src/widgets/ScrollStepDialog.cpp : warna latar preview / teks

INSTALASI
1. Backup folder source D:\Melati COC.
2. Tutup Melati.
3. Extract ZIP ini, overwrite file di D:\Melati COC.
4. Jalankan BUILD_DEVELOPER_OFFLINE.bat.

Folder data tidak disertakan. Profil lama tidak ditimpa.

PENGUJIAN
- Diff layout dari baseline Dashboard 2.0: sama (MainWindow.cpp identik).
- Tes portabel Dashboard 2.0, Upgrade More, Wall Counter: lolos.
- Panjang string stylesheet tunggal: di bawah batas MSVC C2026.
- Kompilasi Qt/MSVC di Windows dan uji tampilan langsung: BELUM DIJALANKAN.
