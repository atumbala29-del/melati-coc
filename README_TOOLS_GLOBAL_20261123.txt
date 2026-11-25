MELATI - TOOLS GLOBAL CONFIG - 23 NOVEMBER 2026

TUJUAN
Semua konfigurasi yang berada di Tools berlaku untuk semua profil Melati.
Tidak berlaku untuk Dashboard / Settings / Lineup; ketiga halaman itu tetap per profil.

MEKANISME PENYIMPANAN
- profiles.json mempunyai satu key root: global_tools_automation.
- Automation: Workers, Zoom Out, Target, Timing (termasuk Legacy Wave),
  Event After Home steps, Upgrade More price colors/crops, dan urutan upgrade
  dibaca dan ditulis dari key global tersebut.
- Tools: Visual Assets, Roles, Flow, Wall Flow, Battle Popup, Recovery, dan
  Resolution sejak sebelumnya memakai data/global atau global AssetLibrary.
- File data/profiles.json lama tidak ditimpa oleh isi ZIP.

MIGRASI SEKALI PADA PERTAMA KALI DIBUKA
- Jika global_tools_automation belum ada, konfigurasi awal disalin dari
  automation milik active_profile yang tercatat terakhir di profiles.json.
- Jika profil tersebut tak ada, gunakan Default.
- Cadangan data/profiles.json.before-global-tools.bak dibuat sebelum migrasi.
- Config automation lama tiap profil dibiarkan sebagai arsip agar tidak ada data
  dihapus. Setelah migrasi, nilainya TIDAK digunakan runtime atau Tools.
- Memilih / menyimpan / membuat / menghapus profil tidak mengganti policy global.

RUNTIME
- Semua profil menerima policy global saat START.
- Proses yang sudah RUNNING memakai snapshot lama sampai sesi berikutnya,
  untuk menghindari perubahan konfigurasi di tengah deployment.
- Multi-instance menulis data global memakai QLockFile dan QSaveFile.

PEMBEDA PROFIL YANG TETAP
- Dashboard: mode farming/rank, target ON/OFF, spell mode, Event enabled.
- Settings: ADB, port MEmu, resolution, threshold, extra click, dll.
- Lineup: jenis dan jumlah pasukan, hero, spell, dan spell delay.

PENGGUNAAN
1. Tutup semua instance Melati dan backup data/profiles.json.
2. Overwrite full source ke D:\Melati COC, tanpa menimpa folder data.
3. Jalankan BUILD_DEVELOPER_OFFLINE.bat.
4. Buka profil yang otomatis dimuat saat startup; periksa Tools > Automation.
5. Sesuaikan satu kali dan klik Save; semua profil berikutnya memakai nilai sama.

Status: pemeriksaan source & test portabel. Build Windows/MEmu belum diuji.
