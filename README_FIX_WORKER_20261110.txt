MELATI V1.0.0 DEVELOPER OFFLINE - WORKER CHECK FIX (10 Nov 2026)

SUMBER
- Melati_UpgradeMore_Dynamic_FullSource.zip (full source)
- Fokus: Tools > Automation > Workers, CHECK_WORKER Wall / Building / Hero.

PERBAIKAN
1. AutomationPage::save() menulis builder dan research dari selector aktif,
   bukan mengandalkan m_draft yang mungkin belum sinkron.
2. SAVE CROP langsung menyimpan counter konfigurasi ke profil Event. Data
   automation lain yang belum disimpan tidak diubah.
3. Setelah Save, konfigurasi builder/research diverifikasi dengan membaca
   hasil persistensinya. Jika gagal, UI mengeluarkan pesan kegagalan.
4. CHECK_WORKER sekarang memberi diagnosis berbeda jika ID aset kosong,
   aset hilang dari library, aset disabled, atau crop invalid.
5. OCR mencoba beberapa pola pembacaan dari satu screenshot. Dua hasil
   valid dengan confidence >=50 harus menyepakati tersedia/total; jika
   berbeda/kurang jelas, upgrade tidak dijalankan.
6. Regression fixture asli 1/5 ditambahkan, tanpa menyertakan screenshot
   yang berisi nama akun atau informasi lainnya.

KEAMANAN
- Angka 0/5 dan 0/6 tetap dianggap tidak ada pekerja tersedia.
- Angka yang tidak jelas, tidak ada garis miring, atau konfigurasi hilang
  tetap menghentikan upgrade. Tidak ada bypass CHECK_WORKER.

MEMASANG
1. Tutup MelatiDeveloper.exe dan simpan backup source.
2. Ekstrak ZIP full source ke D:\Melati COC (overwrite source yang ada).
   Paket ini TIDAK berisi folder data user.
3. Jalankan BUILD_DEVELOPER_OFFLINE.bat.
4. Menu Tools > Automation > Workers, pilih aset Builder Button,
   lalu Counter area dan crop tepat angka 1/5 TANPA tepi kotak emas.
   Menekan SAVE CROP sekarang langsung menulis ke profil Event.
5. Klik Test indicator. Hasil benar: 1/5 Ready.
6. Jalankan Wall Flow. Log benar: [WORKER builder] 1/5 | READY.

BATAS PENGUJIAN
- Source diperiksa dan OCR diuji memakai Tesseract yang tersedia
  di environment ini. Windows/Qt/MEmu native build belum dijalankan di sini.
