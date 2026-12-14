#include "UiLanguage.h"

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QTreeWidget>
#include <QTabWidget>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSaveFile>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QVariant>
#include <QWidget>

#include <array>

namespace
{
struct Translation
{
    const char *indonesian;
    const char *english;
};

constexpr std::array kTranslations = {
    Translation{"Perangkat", "Device"},
    Translation{"Tema", "Theme"},
    Translation{"Tema hanya berlaku untuk sesi ini. Pengaturan tidak dapat disimpan.",
                "Theme applies only to this session. Settings could not be saved."},
    Translation{"5 menit terakhir","Last 5 minutes"},
    Translation{"Belum ada log dalam sesi ini.","No logs in this session yet."},
    Translation{"Tidak ada log yang cocok dengan filter.","No logs match the current filters."},
    Translation{"Tampilan log dijeda.","Log display paused."},
    Translation{"Profil Instance 02","Instance 02 profile"},
    Translation{"Gunakan profil dan port ADB yang berbeda untuk setiap emulator.","Use a different profile and ADB port for each emulator."},
    Translation{"Monitor CPU dan RAM tersedia di Windows.","CPU and RAM monitoring is available on Windows."},
    Translation{"Log Instance 02","Instance 02 log"},
    Translation{"MULAI","START"},
    Translation{"MULAI SEMUA","START ALL"},
    Translation{"HENTIKAN SEMUA","STOP ALL"},
    Translation{"ANTRE","QUEUED"},
    Translation{"Jeda spell","Spell delay"},
    Translation{"Kurangi jumlah","Decrease quantity"},
    Translation{"Tambah jumlah","Increase quantity"},
    Translation{"GLOBAL · Semua Profil","GLOBAL · All Profiles"},
    Translation{"Pemulihan sesi","Session recovery"},
    Translation{"Upgrade More memakai Gold atau Elixir. Cek Builder dapat dimatikan di Tools > Otomasi > Pekerja.",
                "Upgrade More uses Gold or Elixir. Builder checks can be disabled in Tools > Automation > Workers."},
    Translation{"Waktu pertempuran","Battle timing"},
    Translation{"Baca Gold dan Elixir di Home.","Read Gold and Elixir on the Home screen."},
    Translation{"Baca Gold dan Elixir di layar lawan.","Read Gold and Elixir on the opponent’s screen."},
    Translation{"Periksa koneksi ADB pada profil aktif.","Check the ADB connection for the active profile."},
    Translation{"TES OCR ENEMY","TEST ENEMY OCR"},
    Translation{"Klik","Clicks"},
    Translation{"Jeda","Delay"},
    Translation{"Jumlah total klik skill hero pada satu trigger.","Total hero skill clicks per trigger."},
    Translation{"Klik skill hero","Hero skill clicks"},
    Translation{"Jeda hanya berlaku antar klik skill hero. Spell tetap mengikuti jedanya sendiri.","Only hero skill clicks use this delay. Spells keep their own timing."},
    Translation{"Jeda skill hero","Hero skill delay"},
    Translation{"Kontrol, atur, dan jalankan bot.","Control, configure, and run the bot."},
    Translation{"PROFIL & DATA","PROFILE & DATA"},
    Translation{"STATUS RUNTIME","RUNTIME STATUS"},
    Translation{"Simpan otomatis aktif","AUTO-SAVE ON"},
    Translation{"Sesi","Session"},
    Translation{"Kontrol Bot","Bot Control"},
    Translation{"Mode Serangan","Attack Mode"},
    Translation{"Setelah Rank","After Rank"},
    Translation{"Edisi","Edition"},
    Translation{"Lokal · Tanpa server lisensi","Local · No license server"},
    Translation{"Kontrol bot, mode serangan, upgrade, dan otomasi.","Control your bot, manage attack modes, upgrades, and automation."},
    Translation{"GLOBAL · Berlaku untuk semua profil. Tekan Simpan untuk menerapkan.", "GLOBAL · Applies to all profiles. Press Save to apply."},
    Translation{"Area angka tersimpan global untuk semua profil.", "Counter area saved globally for all profiles."},
    Translation{"Area manual global tersimpan. Tekan Simpan untuk menerapkan.", "Global manual area saved. Press Save to apply."},
    Translation{"Titik zoom dipilih. Klik Simpan untuk semua profil.", "Zoom point selected. Press Save for all profiles."},
    Translation{"Legacy Wave: jeda setelah pilih pasukan (ms)","Legacy Wave: delay after selecting unit (ms)"},
    Translation{"Legacy Wave: jeda antar drop (ms)","Legacy Wave: delay between drops (ms)"},
    Translation{"Legacy Wave: jeda antar grup (ms)","Legacy Wave: pause between groups (ms)"},
    Translation{"Legacy Wave: jumlah drop per grup","Legacy Wave: drops per group"},
    Translation{"Battle Popup: interval scan (s)","Battle Popup: scan interval (s)"},
    Translation{"Urutan: cari Wall, pilih Wall, tutup popup, lalu upgrade. Berlaku untuk kedua mode.", "Find Wall, select Wall, close popup, then upgrade. Applies to both modes."},
    Translation{"Semua profil · Disimpan otomatis. Upgrade dimulai setelah semua langkah selesai.", "All profiles · Auto-saved. Upgrade starts after every step completes."},
    Translation{"Lewati jika tombol tidak terlihat", "Skip if the button is not visible"},
    Translation{"Crop angka harga pada tombol. Area mengikuti posisi tombol; harga tidak jelas menghentikan upgrade.", "Crop the price digits. The area follows the button; unreadable prices stop the upgrade."},
    Translation{"Pengaturan warna", "Color settings"},
    Translation{"Reset warna", "Reset colors"},
    Translation{"Minimum merah (%)", "Minimum red (%)"},
    Translation{"Minimum putih (%)", "Minimum white (%)"},
    Translation{"Toleransi hue merah (0–179)", "Red hue tolerance (0–179)"},
    Translation{"Saturasi minimum merah", "Minimum red saturation"},
    Translation{"Kecerahan minimum merah", "Minimum red brightness"},
    Translation{"Saturasi maksimum putih", "Maximum white saturation"},
    Translation{"Kecerahan minimum putih", "Minimum white brightness"},
    Translation{"Tes area harga", "Price area test"},
    Translation{"Kotak hijau = area harga yang dibaca. UNKNOWN menghentikan upgrade.", "Green box = sampled price area. UNKNOWN stops the upgrade."},
    Translation{"Penghitung tidak terbaca sebagai tersedia/total.", "Counter is not readable as available/total."},
    Translation{"Angka pekerja tidak valid.", "Invalid worker count."},
    Translation{"Hasil OCR penghitung tidak konsisten. Upgrade dilewati.", "Counter OCR disagrees. Upgrade skipped."},
    Translation{"Layar/OCR penghitung belum tersedia.", "Screen/counter OCR is unavailable."},
    Translation{"Aset indikator pekerja belum diset/nonaktif.", "Worker indicator asset is unset or disabled."},
    Translation{"Aset indikator pekerja belum dipilih di profil.", "Worker indicator asset is not selected in this profile."},
    Translation{"Aset indikator pekerja tidak ditemukan di library.", "Worker indicator asset is missing from the library."},
    Translation{"Aset indikator pekerja nonaktif.", "Worker indicator asset is disabled."},
    Translation{"Gagal menyimpan konfigurasi pekerja.", "Failed to save worker configuration."},
    Translation{"Area angka tersimpan di profil.", "Counter area saved to the profile."},
    Translation{"Indikator pekerja tidak ditemukan.", "Worker indicator not found."},
    Translation{"Area angka pekerja belum diset atau di luar layar.", "Worker counter area is unset or outside the screen."},
    Translation{"Tesseract belum tersedia.", "Tesseract is unavailable."},
    Translation{"Penghitung kosong.", "Empty counter."},
    Translation{"Pilih role.", "Select a role."},
    Translation{"Jeda/timeout tidak valid.", "Invalid wait/timeout."},
    Translation{"Langkah upgrade tidak boleh opsional.", "Upgrade steps cannot be optional."},
    Translation{"Sesudah konfirmasi wajib verifikasi sebelum aksi lain.", "Verify after confirmation before any other action."},
    Translation{"Cek pekerja harus sebelum memilih target.", "Check workers before selecting the target."},
    Translation{"Pilih target satu kali setelah CHECK_WORKER.", "Select the target once after CHECK_WORKER."},
    Translation{"Konfirmasi satu kali setelah SELECT_TARGET.", "Confirm once after SELECT_TARGET."},
    Translation{"Verifikasi wajib setelah konfirmasi.", "Verification must follow confirmation."},
    Translation{"Wajib CHECK_WORKER, SELECT_TARGET, CONFIRM_UPGRADE, VERIFY_STARTED secara berurutan.", "Required sequence: CHECK_WORKER, SELECT_TARGET, CONFIRM_UPGRADE, VERIFY_STARTED."},
    Translation{"Otomasi", "Automation"},
    Translation{"Upgrade otomatis", "Automatic upgrades"},
    Translation{"Mode Upgrade + Farm · Atur target dan indikator di Tools > Otomasi.", "Upgrade + Farm mode · Configure targets and indicators in Tools > Automation."},
    Translation{"Perlu builder tersedia.", "Requires an available builder."},
    Translation{"Perlu pekerja riset tersedia.", "Requires an available researcher."},
    Translation{"Pilih ikon stabil sebagai aset, lalu crop angka tersedia/total. Nilai 0 atau tidak jelas: lewati upgrade.", "Select a stable icon asset, then crop available/total. Zero or unclear readings skip the upgrade."},
    Translation{"Builder · Wall / Building / Hero", "Builder · Wall / Building / Hero"},
    Translation{"Riset · Troops", "Research · Troops"},
    Translation{"Area angka", "Counter area"},
    Translation{"Tes indikator", "Test indicator"},
    Translation{"Pilih ulang area angka.", "Select the counter area again."},
    Translation{"Pekerja", "Workers"},
    Translation{"Cek Worker sebelum Upgrade", "Check Worker before Upgrade"},
    Translation{"Jika aktif, baca jumlah Builder/Research sebelum upgrade. Jika nonaktif, lewati pemeriksaan Worker untuk Wall, Building, Hero, dan Troops.", "When enabled, read Builder/Research availability before upgrades. When disabled, skip Worker checks for Wall, Building, Hero and Troops."},
    Translation{"Pemeriksaan nonaktif: bot tidak memastikan Builder/Research tersedia. Validasi target dan pembayaran tetap berjalan.", "Check disabled: the bot does not confirm Builder/Research availability. Target and payment verification still run."},
    Translation{"Buka layar Upgrade More di game, lalu pilih area angka harga (putih/merah). Posisi disimpan relatif terhadap tombol Gold/Elixir untuk profil ini. Jika tidak diset, deteksi otomatis lama tetap dipakai.",
        "Open Upgrade More in game, then select the price digits (white/red). The crop is saved relative to the Gold/Elixir button for this profile. Without a crop, the previous automatic detector is used."},
    Translation{"Pilih area warna", "Choose price color area"},
    Translation{"Tes deteksi", "Test detection"},
    Translation{"Otomatis", "Automatic"},
    Translation{"Mode otomatis (default).", "Automatic mode (default)."},
    Translation{"Area manual tersimpan dalam profil. Tekan Simpan untuk menerapkan.", "Manual area configured. Press Save to apply."},
    Translation{"Screenshot gagal.", "Screenshot failed."},
    Translation{"Tombol resource tidak ditemukan. Buka menu Upgrade More di game.", "Resource button not found. Open Upgrade More in game."},
    Translation{"Pilih hanya angka harga Gold/Elixir", "Select only the Gold/Elixir price digits"},
    Translation{"Area harus berada sepenuhnya di dalam tombol yang terdeteksi.", "Area must be fully inside the detected button."},
    Translation{"Area warna tidak valid.", "Invalid color area."},
    Translation{"Area tidak memiliki angka warna merah/putih yang terbaca. Pilih ulang area harga.", "The selected area has no readable red/white price digits. Select the price area again."},
    Translation{"Area tersimpan dalam draft. Tekan Simpan.", "Area added to draft. Press Save."},
    Translation{"Deteksi gagal. Pastikan tombol dan area harga terlihat di Upgrade More.", "Detection failed. Ensure the button and price are visible in Upgrade More."},

    Translation{"Satu target = satu aset dan flow. Urutan baris menentukan prioritas. Semua langkah upgrade wajib berhasil.", "Each target has an asset and flow. Row order sets priority. All upgrade steps are required."},
    Translation{"Tambah target", "Add target"},
    Translation{"Target", "Target"},
    Translation{"Status", "Status"},
    Translation{"Zoom otomatis sebelum Attack", "Auto zoom before Attack"},
    Translation{"Prioritas resource Wall", "Wall resource priority"},
    Translation{"Urutan jenis upgrade", "Upgrade order"},
    Translation{"Flow setelah Return Home. Aktifkan Event di dashboard. Flow kosong berarti tanpa aksi.", "Flow after Return Home. Enable Event on the dashboard. An empty flow performs no actions."},
    Translation{"Per profil · Tekan Simpan untuk menerapkan.", "Per profile · Press Save to apply."},
    Translation{"Area angka tersimpan.", "Counter area saved."},
    Translation{"Area angka belum diset.", "Counter area not set."},
    Translation{"Istirahat maksimum harus >= minimum.", "Maximum rest must be >= minimum."},
    Translation{"Indikator builder dan riset harus memakai aset berbeda.", "Builder and research indicators must use different assets."},
    Translation{"Tersimpan.", "Saved."},
    Translation{"Gagal menyimpan.", "Save failed."},
    Translation{"Indikator tidak ditemukan. Pilih aset yang terlihat.", "Indicator not found. Select a visible asset."},
    Translation{"Crop angka tersedia/total", "Crop available/total counter"},
    Translation{"Area angka tersimpan dalam draft. Tekan Simpan.", "Counter area added to draft. Press Save."},
    Translation{"Siap", "Ready"},
    Translation{"Tidak tersedia", "Unavailable"},
    Translation{"Aktif", "Enabled"},
    Translation{"Nonaktif", "Disabled"},
    Translation{"Target upgrade", "Upgrade target"},
    Translation{"Nama", "Name"},
    Translation{"Aset target", "Target asset"},
    Translation{"CHECK_WORKER sebelum SELECT_TARGET. VERIFY_STARTED memakai indikator baru setelah konfirmasi, bukan tombol upgrade.", "CHECK_WORKER precedes SELECT_TARGET. VERIFY_STARTED must match a new indicator after confirmation, separate from the upgrade button."},
    Translation{"Pilih aset target.", "Select a target asset."},
    Translation{"Draft diperbarui. Tekan Simpan.", "Draft updated. Press Save."},
    Translation{"Tersedia > 0; hasil tidak jelas dilewati.", "Available > 0; unclear readings skip the upgrade."},
    Translation{"Aset target pada baris ini", "Target asset for this row"},
    Translation{"Opsional", "Optional"},
    Translation{"Langkah otomasi", "Automation step"},
    Translation{"Aksi", "Action"},
    Translation{"Pilih aset", "Select asset"},
    Translation{"Role", "Role"},
    Translation{"Jeda / timeout (s)", "Wait / timeout (s)"},
    Translation{"Builder tersedia > 0. Atur indikator di Tools > Otomasi.", "Available builders > 0. Configure the indicator in Tools > Automation."},
    Translation{"Batas restart berturut-turut", "Consecutive restart limit"},
    Translation{"Jeda restart (s)", "Restart delay (s)"},
    Translation{"Tunggu buka game (s)", "Game launch timeout (s)"},
    Translation{"Jumlah zoom otomatis", "Auto zoom count"},
    Translation{"Cek Gold/Elixir tiap N attack", "Check Gold/Elixir every N attacks"},
    Translation{"Metode Zoom Out", "Zoom Out method"},
    Translation{"MEmu native (stabil, posisi bawaan)", "MEmu native (stable, fixed position)"},
    Translation{"ADB pinch (eksperimental, posisi custom)", "ADB pinch (experimental, custom position)"},
    Translation{"Jumlah zoom bisa diatur. MEmu native tidak mendukung posisi X/Y; pilih ADB pinch untuk titik custom, tetapi uji dulu di emulator.",
        "Zoom count is adjustable. Native MEmu has no X/Y support; use experimental ADB pinch for custom center and verify it on your emulator."},
    Translation{"Zoom pinch: posisi X (%)", "Pinch zoom: X position (%)"},
    Translation{"Zoom pinch: posisi Y (%)", "Pinch zoom: Y position (%)"},
    Translation{"Zoom pinch: radius awal (%)", "Pinch zoom: starting radius (%)"},
    Translation{"Zoom pinch: radius akhir (%)", "Pinch zoom: ending radius (%)"},
    Translation{"Zoom pinch: durasi (ms)", "Pinch zoom: duration (ms)"},
    Translation{"Zoom: jeda antar gerakan (ms)", "Zoom: pause between steps (ms)"},
    Translation{"Zoom: jeda sesudah selesai (ms)", "Zoom: settle delay (ms)"},
    Translation{"Capture layar CoC & pilih titik Zoom", "Capture CoC screen & select Zoom point"},
    Translation{"Reset Zoom default", "Reset Zoom to defaults"},
    Translation{"Zoom Out", "Zoom Out"},
    Translation{"Zoom Out menggunakan perintah native MEmu. Jumlah dan jeda bisa diatur; posisi X/Y mengikuti emulator dan tidak bisa dipilih dari screenshot.",
        "Zoom Out uses native MEmu commands. Count and delays can be configured; X/Y position is controlled by the emulator and cannot be selected in a screenshot."},
    Translation{"Atur Zoom Out langsung dari screenshot CoC. Klik lokasi pada gambar untuk memilih pusat pinch.",
        "Configure Zoom Out from a CoC screenshot. Click the image to choose the pinch center."},
    Translation{"MEmu native tidak menerima koordinat X/Y. Capture titik custom otomatis memilih ADB pinch, yang harus diuji pada emulator.",
        "Native MEmu ignores X/Y coordinates. Capturing a custom point selects experimental ADB pinch, which must be verified in your emulator."},
    Translation{"Mode native MEmu: titik zoom menggunakan posisi bawaan emulator.",
        "Native MEmu: the zoom center is controlled by the emulator."},
    Translation{"Titik pusat Zoom Out", "Zoom Out center"},
    Translation{"Pilih posisi Zoom dari layar CoC", "Select Zoom position from CoC screen"},
    Translation{"Klik screenshot CoC untuk memilih pusat zoom. Tanda hijau menunjukkan titik input Ctrl + mouse wheel.",
                "Click the screenshot to set the zoom center. The green marker shows where Ctrl + mouse wheel will apply."},
    Translation{"Posisi custom memakai Ctrl + mouse wheel di jendela MEmu (Windows). Saat dijalankan, fokus dan kursor akan berpindah sementara. Uji dahulu satu langkah.",
                "Custom zoom uses Ctrl + mouse wheel in the MEmu window on Windows. Focus and the pointer will move briefly. Test one step first."},
    Translation{"Titik valid untuk Ctrl + Wheel. Uji zoom setelah menyimpan.", "Valid zoom point. Test zoom after saving."},
    Translation{"Drag kotak hanya pada bagian gambar yang unik dan stabil. ENTER/SPACE untuk simpan, ESC untuk batal.",
                "Drag over a distinctive area that stays the same. Press Enter or Space to save, or Esc to cancel."},
    Translation{"Pilih %1 sampai %2 titik. Klik kiri menambah titik, klik kanan membatalkan titik terakhir. Urutan klik disimpan.",
                "Select %1 to %2 points. Left-click to add a point. Right-click to undo. The selection order is saved."},
    Translation{"SIMPAN POTONGAN", "SAVE CROP"},
    Translation{"SIMPAN TITIK", "SAVE POINTS"},
    Translation{"Klik pada screenshot CoC untuk memilih titik tengah zoom. Garis kuning = awal gerakan, titik biru = akhir gerakan.",
        "Click the CoC screenshot to choose the zoom center. Yellow marks = gesture start, blue marks = gesture end."},
    Translation{"Ambil ulang layar CoC", "Recapture CoC screen"},
    Translation{"Titik tengah (50%, 50%)", "Center point (50%, 50%)"},
    Translation{"Titik X", "X position"},
    Translation{"Titik Y", "Y position"},
    Translation{"Radius awal", "Start radius"},
    Translation{"Radius akhir", "End radius"},
    Translation{"Radius akhir harus lebih kecil dari radius awal.", "End radius must be smaller than start radius."},
    Translation{"Mode posisi custom menggunakan ADB pinch eksperimental. MEmu native tidak mendukung koordinat X/Y.",
        "Custom position uses experimental ADB pinch. Native MEmu does not support X/Y coordinates."},
    Translation{"Posisi valid. Tekan Gunakan titik zoom untuk menyimpan.",
        "Valid point. Click Apply zoom point to save."},
    Translation{"Gunakan titik zoom", "Apply zoom point"},
    Translation{"Pilih titik Zoom dari screenshot", "Select Zoom center from screenshot"},
    Translation{"Pilih pusat Zoom Out", "Select Zoom Out center"},
    Translation{"Posisi Zoom tersimpan di draft. Tekan Simpan dan uji ADB pinch.", "Zoom position updated in draft. Save and test the experimental ADB pinch."},

    Translation{"Jeda Next Enemy (s)", "Next Enemy delay (s)"},
    Translation{"Jeda Return Home (s)", "Return Home delay (s)"},
    Translation{"Istirahat minimum (s)", "Minimum rest (s)"},
    Translation{"Istirahat maksimum (s)", "Maximum rest (s)"},
    Translation{"Forward Rank setelah (s)", "Rank Forward after (s)"},
    Translation{"Skill hero bawaan setelah (s)", "Legacy hero skill after (s)"},
    Translation{"Batas Add Wall", "Add Wall limit"},
    Translation{"Batas Remove Wall", "Remove Wall limit"},
    Translation{"Batas putaran Wall", "Wall cycle limit"},
    Translation{"Jeda aksi Wall (s)", "Wall action delay (s)"},
    Translation{"Batas target upgrade per siklus", "Upgrade target limit per cycle"},
    Translation{"Simpan", "Save"},
    Translation{"Batal", "Cancel"},
    Translation{"Hapus", "Delete"},
    Translation{"Flow Wall", "Wall Flow"},
    Translation{"Atur scroll", "Configure scroll"},
    Translation{"Awal X", "Start X"},
    Translation{"Awal Y", "Start Y"},
    Translation{"Atas", "Up"},
    Translation{"Bawah", "Down"},
    Translation{"Kiri", "Left"},
    Translation{"Kanan", "Right"},
    Translation{"Arah jari", "Finger direction"},
    Translation{"Panjang scroll", "Scroll distance"},
    Translation{"Durasi gesture", "Gesture duration"},
    Translation{"Jumlah / batas scroll", "Count / scroll limit"},
    Translation{"Jeda setelah scroll", "Settle after scroll"},
    Translation{"Berhenti saat role terlihat", "Stop when role is visible"},
    Translation{"Tanpa target", "No target"},
    Translation{"Ambil layar", "Capture screen"},
    Translation{"Akhir: %1%, %2%", "End: %1%, %2%"},
    Translation{"Preview jalur • klik untuk posisi awal", "Path preview · click to set start"},
    Translation{"Klik gambar untuk posisi awal. Arah mengikuti gerakan jari.", "Click to set start. Direction follows finger movement."},
    Translation{"Posisi dan jarak memakai % layar emulator. Arah = gerakan jari.", "Position and distance use % of emulator screen. Direction = finger movement."},
    Translation{"Capture emulator gagal.", "Emulator capture failed."},
    Translation{"Ujung scroll keluar layar. Kurangi jarak atau ubah posisi awal.", "Scroll ends outside the screen. Reduce distance or change start position."},
    Translation{"Hentikan bot sebelum mengubah scroll.", "Stop the bot before editing scroll."},
    Translation{"Atur langkah untuk membuka Builder dan mencari Wall. Berlaku untuk kedua mode upgrade.", "Set steps to open Builder and find Wall. Applies to both upgrade modes."},
    Translation{"Semua profil · Disimpan otomatis. Setelah flow, bot memilih Wall dan menjalankan upgrade.", "All profiles · Auto-saved. After this flow, the bot selects Wall and runs upgrades."},
    Translation{"Flow kosong: upgrade Wall dilewati.", "Empty flow: Wall upgrades are skipped."},
    Translation{"Ganti Flow Wall dengan langkah bawaan?", "Replace Wall Flow with default steps?"},
    Translation{"Langkah Wall", "Wall step"},
    Translation{"Langkah", "Step"},
    Translation{"Naik", "Move up"},
    Translation{"Turun", "Move down"},
    Translation{"Jeda (detik)", "Wait (seconds)"},
    Translation{"Jumlah klik", "Click count"},
    Translation{"SESI TERAKHIR", "LAST SESSION"},
    Translation{"Profil sesi: %1", "Session profile: %1"},
    Translation{"Belum ada sesi.", "No session yet."},
    Translation{"Belum dimuat", "Not loaded"},
    Translation{"Gagal simpan", "Save failed"},
    Translation{"Tersimpan", "Saved"},
    Translation{"Dimuat", "Loaded"},
    Translation{"Simpan profil aktif.", "Save the active profile."},
    Translation{"Profil aktif: %1. Pilih profil lain lalu Muat.", "Active profile: %1. Select another profile, then Load."},
    Translation{"Perubahan belum tersimpan. Tekan Simpan untuk mencoba lagi.", "Changes are not saved. Press Save to retry."},
    Translation{"Perubahan disimpan otomatis ke profil aktif.", "Changes are saved automatically to the active profile."},
    Translation{"Perubahan belum tersimpan", "Unsaved changes"},
    Translation{"Simpan perubahan profil aktif sebelum memuat profil?", "Save changes to the active profile before loading a profile?"},
    Translation{"Edit aset", "Edit asset"},
    Translation{"Jadikan utama", "Set primary"},
    Translation{"Nama aset wajib diisi.", "Asset name is required."},
    Translation{"Kategori wajib diisi.", "Category is required."},
    Translation{"Confidence harus antara 0.10 dan 0.99.", "Confidence must be between 0.10 and 0.99."},
    Translation{"Daftar aset tidak valid. Perubahan tidak disimpan.", "Invalid asset library. Changes were not saved."},
    Translation{"Gagal menyimpan perubahan aset.", "Could not save asset changes."},
    Translation{"Gambar utama harus memiliki file yang tersedia.", "The primary image must have an available file."},
    Translation{"ID dan gambar tetap. Tipe deployment pada lineup lama tidak berubah.", "ID and images are preserved. Existing lineup deployment types stay unchanged."},
    Translation{"Ubah nama, kategori, role, dan confidence saat bot berhenti.", "Edit name, category, role and confidence while the bot is stopped."},
    Translation{"SESI", "SESSION"},
    Translation{"Serangan", "Attacks"},
    Translation{"Jumlah siklus battle yang mulai dijalankan.", "Number of battle cycles started."},
    Translation{"Aksi pemulihan popup, foreground, dan restart CoC.", "Popup, foreground and CoC restart recovery actions."},
    Translation{"Reset saat mulai sesi baru. Hasil tetap terlihat setelah bot berhenti.", "Resets for a new session. Results remain visible after the bot stops."},
    Translation{"Gambar aset", "Asset images"},
    Translation{"Klik gambar untuk preview.", "Click an image to preview."},
    Translation{"Utama", "Primary"},
    Translation{"Varian %1", "Variant %1"},
    Translation{"Hapus gambar", "Delete image"},
    Translation{"Hapus aset", "Delete asset"},
    Translation{"Hapus gambar ini dari aset?", "Delete this image from the asset?"},
    Translation{"Varian lain akan menjadi gambar utama.", "Another variant will become the primary image."},
    Translation{"Hapus aset beserta semua gambarnya?", "Delete the asset and all its images?"},
    Translation{"Hapus aset beserta semua gambarnya.", "Delete the asset and all its images."},
    Translation{"Gambar terakhir. Gunakan Delete aset.", "Last image. Use Delete asset."},
    Translation{"Aset atau gambar tidak valid.", "Invalid asset or image."},
    Translation{"Gagal membuka daftar aset.", "Could not open the asset library."},
    Translation{"Daftar aset tidak valid. Gambar tidak dihapus.", "Invalid asset library. No image was deleted."},
    Translation{"Aset sudah tidak tersedia.", "The asset is no longer available."},
    Translation{"Gambar sudah tidak tersedia. Muat ulang daftar aset.", "The image is no longer available. Reload the asset library."},
    Translation{"Gambar terakhir tidak dapat dihapus di sini. Gunakan Delete aset.", "The last image cannot be deleted here. Use Delete asset."},
    Translation{"Gagal menyimpan daftar aset. Gambar tidak dihapus.", "Could not save the asset library. No image was deleted."},
    Translation{"Gambar dilepas dari aset. File di luar folder aset tetap disimpan.", "Image removed from the asset. The file outside the asset folder was preserved."},
    Translation{"Gambar dilepas dari aset, tetapi file masih terkunci dan belum terhapus.", "Image removed from the asset, but the file is locked and could not be deleted."},
    Translation{"LOKAL", "LOCAL"},
    Translation{"Tanpa aktivasi, batas waktu, atau koneksi server lisensi.", "No activation, expiry, or license server connection."},
    Translation{"Pengaturan", "Settings"},
    Translation{"Bagian", "Section"},
    Translation{"Varian baru", "Add variant"},
    Translation{"Capture ulang", "Recapture"},
    Translation{"Aset", "Asset"},
    Translation{"Varian", "Variants"},
    Translation{"Gambar", "Images"},
    Translation{"Mode spell", "Spell drop"},
    Translation{"Setelah Rank", "After Rank"},
    Translation{"Aktivasi lisensi", "License activation"},
    Translation{"Pilih aset untuk melihat detail.", "Select an asset to view details."},
    Translation{"Gambar belum tersedia.", "Image unavailable."},
    Translation{"Emulator, target resource, dan battle.", "Emulator, resource targets, and battle."},
    Translation{"Preset mengikuti profil aktif.", "Settings follow the active profile."},
    Translation{"Samakan resolusi emulator dengan preset di Tools.", "Match the emulator resolution to the preset in Tools."},
    Translation{"TERSIMPAN OTOMATIS", "AUTO-SAVED"},
    Translation{"PROFIL AKTIF", "ACTIVE PROFILE"},
    Translation{"TARGET ADB", "ADB TARGET"},
    Translation{"RESOLUSI", "RESOLUTION"},
    Translation{"Wall dan resource", "Walls and resources"},
    Translation{"Kumpulkan resource", "Collect resources"},
    Translation{"Kejar peringkat", "Climb the ranks"},
    Translation{"Pilih profil, lalu Muat.", "Select a profile, then Load."},
    Translation{"Kelola profil", "Manage profiles"},
    Translation{"Profil baru", "New profile"},
    Translation{"Hapus profil", "Delete profile"},
    Translation{"Pustaka", "Library"},
    Translation{"Sistem", "System"},
    Translation{"Tambah aset", "Add asset"},
    Translation{"Capture aset baru", "Capture new asset"},
    Translation{"Semua kategori", "All categories"},
    Translation{"Cari aset, role, atau kategori...", "Search assets, roles, or categories..."},
    Translation{"%1 dari %2 aset", "%1 of %2 assets"},
    Translation{"Pustaka masih kosong", "Your library is empty"},
    Translation{"Aset tidak ditemukan", "No matching assets"},
    Translation{"Tambah gambar dari emulator untuk mulai.", "Capture an emulator image to get started."},
    Translation{"Ubah kata pencarian atau kategori.", "Change the search or category."},
    Translation{"Resolusi capture dan tingkat keyakinan", "Capture resolution and confidence"},
    Translation{"Pindah ke atas", "Move up"},
    Translation{"Pindah ke bawah", "Move down"},
    Translation{"Tambah langkah", "Add step"},
    Translation{"Editor langkah", "Step editor"},
    Translation{"Pilih aksi dan target langkah.", "Choose an action and its target."},
    Translation{"Akses workspace Anda", "Access your workspace"},
    Translation{"Aktifkan Melati di perangkat ini.", "Activate Melati on this device."},
    Translation{"Perangkat terikat", "Bound device"},
    Translation{"Mulai setelah aktivasi pertama.", "Starts after the first activation."},
    Translation{"Path ke adb.exe", "Path to adb.exe"},
    Translation{"Cari dalam log...", "Search logs..."},
    Translation{"Detail", "Details"},
    Translation{"Koneksi Emulator", "Emulator Connection"},
    Translation{"Simpan confidence", "Save confidence"},
    Translation{"Keyakinan", "Confidence"},
    Translation{"%1 aset tersedia untuk lineup.", "%1 assets available for your lineup."},

    Translation{"Dashboard", "Dashboard"},
    Translation{"Atur mode dan jalankan bot.", "Set the mode and run the bot."},
    Translation{"Lisensi", "License"},
    Translation{"AKTIF", "ACTIVE"},
    Translation{"TIDAK BERLISENSI", "UNLICENSED"},
    Translation{"DIBLOKIR", "BLOCKED"},
    Translation{"DICABUT", "REVOKED"},
    Translation{"KEDALUWARSA", "EXPIRED"},
    Translation{"SEUMUR HIDUP", "LIFETIME"},
    Translation{"SISA DURASI", "TIME LEFT"},
    Translation{"BERAKHIR", "EXPIRES"},
    Translation{"Mode Serangan", "Attack Mode"},
    Translation{"MODE PENURUNAN SPELL", "SPELL DROP MODE"},
    Translation{"Pola jatuh spell.", "Spell drop pattern."},
    Translation{"Profile %1 · Atur titik di Tools.", "Profile %1 · Set points in Tools."},
    Translation{"SETELAH RANK", "AFTER RANK"},
    Translation{"Khusus mode Rank.", "Rank mode only."},
    Translation{"Event setelah Home", "Event After Home"},
    Translation{"Jalankan event setelah pulang.", "Run event after returning Home."},
    Translation{"Wall (Upgrade More)", "Wall (Upgrade More)"},
    Translation{"Upgrade More (Add/Remove Wall). Pemeriksaan Builder dapat diatur di Tools > Automation > Workers.", "Upgrade More (Add/Remove Wall). Configure the Builder check under Tools > Automation > Workers."},
    Translation{"Popup Pertempuran", "Battle Popup"},
    Translation{"Deteksi popup saat battle.", "Detect popups during battle."},
    Translation{"Ingat Posisi Window", "Remember Window Position"},
    Translation{"Simpan ukuran dan posisi.", "Save window size and position."},
    Translation{"Flow Kustom", "Custom Flows"},
    Translation{"Flow Kustom", "Custom Flow"},
    Translation{"FLOW KUSTOM", "CUSTOM FLOW"},
    Translation{"Kontrol Bot", "Bot Control"},
    Translation{"SIAP", "READY"},
    Translation{"BERJALAN", "RUNNING"},
    Translation{"BERHENTI", "STOPPED"},
    Translation{"MENGHENTIKAN", "STOPPING"},
    Translation{"MEMULAI", "STARTING"},
    Translation{"SERANGAN MANUAL", "MANUAL ATTACK"},
    Translation{"MULAI BOT", "START BOT"},
    Translation{"HENTIKAN", "STOP"},
    Translation{"SERANG SEKARANG", "ATTACK NOW"},
    Translation{"FARM SAJA", "FARM ONLY"},
    Translation{"TENGAH BASE", "BASE CENTER"},
    Translation{"TITIK KUSTOM", "CUSTOM POINTS"},
    Translation{"Konfigurasi", "Configuration"},
    Translation{"Atur emulator dan batas bot.", "Set emulator and bot limits."},
    Translation{"Koneksi Emulator", "Emulator Connection"},
    Translation{"PILIH FILE", "BROWSE"},
    Translation{"Port Emulator", "Emulator Port"},
    Translation{"Resolusi", "Resolution"},
    Translation{"Batas Loot Farming", "Farming Loot Limits"},
    Translation{"Minimum loot untuk menyerang.", "Minimum loot required to attack."},
    Translation{"Minimum Gold", "Minimum Gold"},
    Translation{"Minimum Elixir", "Minimum Elixir"},
    Translation{"Batas Upgrade Wall", "Wall Upgrade Limits"},
    Translation{"Minimum resource untuk upgrade wall.", "Minimum resources for wall upgrades."},
    Translation{"Pengaturan Battle", "Battle Settings"},
    Translation{"Tambahan Klik", "Extra Clicks"},
    Translation{"Waktu Menyerah (detik)", "Surrender Time (seconds)"},
    Translation{"Susunan Pasukan", "Lineup Builder"},
    Translation{"Atur urutan troop, hero, dan spell.", "Arrange troops, heroes, and spells."},
    Translation{"Tambah Item Lineup", "Add Lineup Item"},
    Translation{"ASET VISUAL", "VISUAL ASSET"},
    Translation{"JUMLAH", "QTY"},
    Translation{"TAMBAH ASET", "ADD ASSET"},
    Translation{"HAPUS SEMUA", "CLEAR ALL"},
    Translation{"URUTAN DEPLOYMENT", "DEPLOYMENT ORDER"},
    Translation{"Mengikuti urutan battle bar.", "Matches the battle bar order."},
    Translation{"Tahan nomor baris, lalu geser.", "Hold the row number and drag."},
    Translation{"Tahan dan geser untuk mengubah urutan lineup.", "Hold and drag to reorder the lineup."},
    Translation{"Pegangan urutan lineup", "Lineup reorder handle"},
    Translation{"Lineup masih kosong", "No lineup yet"},
    Translation{"Pilih aset lalu tekan Tambah Aset.", "Select an asset, then press Add Asset."},
    Translation{"HAPUS", "DELETE"},
    Translation{"KETERAMPILAN", "SKILL"},
    Translation{"JEDA", "DELAY"},
    Translation{"Tools & Otomasi", "Tools & Automation"},
    Translation{"PENGATURAN VISUAL", "VISUAL SETUP"},
    Translation{"Kelola aset, flow, dan diagnostik.", "Manage assets, flows, and diagnostics."},
    Translation{"Aset Visual", "Visual Assets"},
    Translation{"Peran Sistem", "System Roles"},
    Translation{"Recovery", "Recovery"},
    Translation{"Pengaturan Resolusi", "Resolution Setup"},
    Translation{"Flow Biasa", "Standard Flow"},
    Translation{"Flow Rank", "Rank Flow"},
    Translation{"Flow Battle", "Battle Flow"},
    Translation{"Diagnostik", "Diagnostics"},
    Translation{"Pustaka Aset Visual", "Visual Asset Library"},
    Translation{"Aset Visual", "Visual Asset"},
    Translation{"Capture gambar dari emulator lalu simpan.", "Capture an emulator image and save it."},
    Translation{"NAMA", "NAME"},
    Translation{"KATEGORI", "CATEGORY"},
    Translation{"PERAN SISTEM (OPSIONAL)", "SYSTEM ROLE (OPTIONAL)"},
    Translation{"TINGKAT KEYAKINAN", "CONFIDENCE"},
    Translation{"CAPTURE && TAMBAH ASET", "CAPTURE && ADD ASSET"},
    Translation{"SCAN LINEUP AKTIF", "SCAN ACTIVE LINEUP"},
    Translation{"Capture, crop, lalu tekan Enter.", "Capture, crop, then press Enter."},
    Translation{"Peran Visual Sistem", "System Visual Roles"},
    Translation{"Peran Sistem", "System Role"},
    Translation{"Simpan gambar tombol penting bot.", "Save images of important bot buttons."},
    Translation{"Event Setelah Kembali Home", "After Return Home Event"},
    Translation{"Siapkan hingga lima tombol event.", "Configure up to five event buttons."},
    Translation{"Ganti gambar atau tambah variasi.", "Replace an image or add a variant."},
    Translation{"Pemantau Popup Battle", "Battle Popup Watcher"},
    Translation{"Deteksi dan tutup popup saat battle.", "Detect and close popups during battle."},
    Translation{"Status watcher diatur dari Dashboard.", "Watcher status is controlled from Dashboard."},
    Translation{"+ TAMBAH POPUP", "+ ADD POPUP"},
    Translation{"Tombol Penyelamat", "Recovery Buttons"},
    Translation{"Urutan pertama yang terdeteksi akan diklik.", "The first detected item will be clicked."},
    Translation{"ROLE TOMBOL", "BUTTON ROLE"},
    Translation{"NAMA TAMPILAN", "DISPLAY NAME"},
    Translation{"Contoh: Return Home", "Example: Return Home"},
    Translation{"Pilih atau ketik role baru", "Select or type a new role"},
    Translation{"+ TAMBAH TOMBOL", "+ ADD BUTTON"},
    Translation{"Berlaku pada START BOT berikutnya.", "Applies on the next START BOT."},
    Translation{"KLIK", "CLICKS"},
    Translation{"Nama tombol recovery", "Recovery button name"},
    Translation{"Belum ada tombol recovery. Tambahkan role atau gunakan Reset Default.", "No recovery buttons. Add a role or use Reset Default."},
    Translation{"Preset Resolusi Global", "Global Resolution Preset"},
    Translation{"Simpan area OCR dan titik deploy per resolusi.", "Save OCR areas and deploy points per resolution."},
    Translation{"RESOLUSI EMULATOR", "EMULATOR RESOLUTION"},
    Translation{"Area Koordinat OCR", "OCR Coordinate Areas"},
    Translation{"Atur area angka Gold dan Elixir.", "Set the Gold and Elixir number areas."},
    Translation{"Geometri Deployment per Sisi", "Deployment Geometry per Attack Side"},
    Translation{"Atur pusat base serta titik troop dan spell.", "Set the base center, troop points, and spell points."},
    Translation{"RESET DEPLOY RESOLUSI INI", "RESET DEPLOY FOR THIS RESOLUTION"},
    Translation{"Flow Biasa | Home ke Search", "Standard Flow | Home to Search"},
    Translation{"Flow Rank | Home ke Rank Search", "Rank Flow | Home to Rank Search"},
    Translation{"Atur langkah sebelum mencari lawan.", "Set the steps used before searching for an opponent."},
    Translation{"Atur langkah pencarian Rank.", "Set the Rank search steps."},
    Translation{"AKSI", "ACTION"},
    Translation{"PERAN SISTEM", "SYSTEM ROLE"},
    Translation{"ASET KUSTOM", "CUSTOM ASSET"},
    Translation{"NILAI / DETIK", "VALUE / SEC"},
    Translation{"NILAI / DETIK / JUMLAH", "VALUE / SEC / COUNT"},
    Translation{"LABEL LANGKAH (OPSIONAL)", "STEP LABEL (OPTIONAL)"},
    Translation{"TAMBAH LANGKAH", "ADD STEP"},
    Translation{"PERBARUI LANGKAH", "UPDATE STEP"},
    Translation{"BERSIHKAN", "CLEAR"},
    Translation{"RESET DEFAULT", "RESET DEFAULT"},
    Translation{"Atur urutan aksi saat battle.", "Set the action order during battle."},
    Translation{"ASET", "ASSET"},
    Translation{"NILAI / JUMLAH", "VALUE / COUNT"},
    Translation{"MODE TARGET", "TARGET MODE"},
    Translation{"Buat dan rangkai flow sendiri.", "Create and chain custom flows."},
    Translation{"Belum ada Flow Kustom. Klik + FLOW BARU.", "No Custom Flow yet. Click + NEW FLOW."},
    Translation{"Jalankan flow ini saja.", "Run only this flow."},
    Translation{"Action tambahan tersedia di pilihan aksi.", "Additional actions are available in the action list."},
    Translation{"RUN AFTER memilih flow lanjutan.", "RUN AFTER selects the next flow."},
    Translation{"REQUIRED berhenti saat gagal. SKIPPABLE lanjut.", "REQUIRED stops on failure. SKIPPABLE continues."},
    Translation{"+ FLOW BARU", "+ NEW FLOW"},
    Translation{"DUPLIKAT", "DUPLICATE"},
    Translation{"JALANKAN TES", "RUN TEST"},
    Translation{"NAMA FLOW", "FLOW NAME"},
    Translation{"EKSEKUSI", "EXECUTION"},
    Translation{"JALANKAN SETELAH", "RUN AFTER"},
    Translation{"SETELAH SELESAI", "AFTER COMPLETE"},
    Translation{"FLOW BERIKUTNYA", "NEXT FLOW"},
    Translation{"SIMPAN PENGATURAN FLOW", "SAVE FLOW SETTINGS"},
    Translation{"Langkah Flow", "Flow Steps"},
    Translation{"SAAT GAGAL", "ON FAIL"},
    Translation{"TARGET FLOW", "RUN FLOW TARGET"},
    Translation{"BATAL EDIT", "CANCEL EDIT"},
    Translation{"TAMPILKAN TOMBOL", "SHOW BUTTON"},
    Translation{"SEMBUNYIKAN", "HIDDEN"},
    Translation{"HANYA MANUAL", "MANUAL ONLY"},
    Translation{"SETELAH FLOW", "AFTER FLOW"},
    Translation{"HENTIKAN FLOW", "STOP FLOW"},
    Translation{"JALANKAN FLOW", "RUN FLOW"},
    Translation{"WAJIB", "REQUIRED"},
    Translation{"BOLEH DILEWATI", "SKIPPABLE"},
    Translation{"REQUIRED: berhenti jika gagal. SKIPPABLE: lanjut.", "REQUIRED: stop on failure. SKIPPABLE: continue."},
    Translation{"Cek koneksi emulator dan OCR.", "Check the emulator connection and OCR."},
    Translation{"TES KONEKSI ADB", "TEST ADB CONNECTION"},
    Translation{"TES OCR HOME", "TEST HOME OCR"},
    Translation{"Log Runtime", "Runtime Log"},
    Translation{"Cari, filter, atau ekspor log bot.", "Search, filter, or export bot logs."},
    Translation{"Cari dalam log...", "Search logs..."},
    Translation{"Semua level", "All levels"},
    Translation{"Peringatan", "Warning"},
    Translation{"JEDA LOG", "PAUSE"},
    Translation{"LANJUTKAN", "RESUME"},
    Translation{"SALIN", "COPY"},
    Translation{"EKSPOR", "EXPORT"},
    Translation{"BERSIHKAN LOG", "CLEAR"},
    Translation{"Log bot akan tampil di sini.", "Bot logs will appear here."},
    Translation{"NAVIGASI", "NAVIGATION"},
    Translation{"STATUS RUNTIME", "RUNTIME STATUS"},
    Translation{"PROFIL", "PROFILES"},
    Translation{"MUAT", "LOAD"},
    Translation{"SIMPAN", "SAVE"},
    Translation{"BARU", "NEW"},
    Translation{"TES", "TEST"},
    Translation{"TAMBAH VARIASI", "ADD VARIANT"},
    Translation{"CAPTURE ULANG", "RECAPTURE"},
    Translation{"GANTI", "REPLACE"},
    Translation{"BATAL", "CANCEL"},
    Translation{"AUTO-SAVE", "AUTO-SAVE"},
    Translation{"BAHASA", "LANGUAGE"},
    Translation{"TAMPILAN", "APPEARANCE"},
    Translation{"Klasik", "Classic"},
    Translation{"Modern", "Modern"},
    Translation{"Melati v1.0.0 - Aktivasi Lisensi", "Melati v1.0.0 - License Activation"},
    Translation{"MELATI · KONTROL LISENSI", "MELATI · LICENSE CONTROL"},
    Translation{"Aktivasi Lisensi", "License Activation"},
    Translation{"Masukkan key untuk mengaktifkan perangkat ini.", "Enter a key to activate this device."},
    Translation{"TEMPEL", "PASTE"},
    Translation{"COBA LAGI", "RETRY"},
    Translation{"TUTUP", "CLOSE"},
    Translation{"AKTIFKAN", "ACTIVATE"},
    Translation{"ID Perangkat", "Device ID"},
    Translation{"Verifikasi", "Verified"},
    Translation{"Server", "Server"},
    Translation{"License Key", "License Key"},
    Translation{"Memeriksa lisensi...", "Checking license..."},
    Translation{"Belum ada lisensi aktif. Masukkan License Key.", "No active license. Enter a License Key."},
    Translation{"Lisensi tidak valid. Masukkan License Key baru.", "Invalid license. Enter a new License Key."},
    Translation{"Lisensi tidak lagi valid. Masukkan License Key baru.", "The license is no longer valid. Enter a new License Key."},
    Translation{"Validasi lisensi ke server...", "Validating license with the server..."},
    Translation{"Lisensi tidak valid.", "Invalid license."},
    Translation{"Mengaktifkan lisensi...", "Activating license..."},
    Translation{"Aktivasi gagal.", "Activation failed."},
    Translation{"Profile tidak ditemukan.", "Profile not found."},
    Translation{"Gagal menyimpan profile.", "Failed to save the profile."},
    Translation{"Profile Baru", "New Profile"},
    Translation{"Nama profile baru:", "New profile name:"},
    Translation{"Nama profile sudah ada.", "Profile name already exists."},
    Translation{"Gagal membuat profile baru.", "Failed to create the profile."},
    Translation{"Profile Default tidak bisa dihapus.", "The Default profile cannot be deleted."},
    Translation{"Hapus Profile", "Delete Profile"},
    Translation{"Gagal menghapus profile.", "Failed to delete the profile."},
    // Dashboard 2.0: only presentation labels, no new runtime configuration.
    Translation{"Tidak ada target upgrade aktif. Bot akan tetap farming tanpa upgrade.",
                "No upgrade targets enabled. The bot continues farming without upgrades."},
    Translation{"%1 target aktif. Akan dijalankan setelah Rank beralih ke Farm + Auto Upgrade.",
                "%1 active targets. They run after Rank switches to Farm + Auto Upgrade."},
    Translation{"%1 target aktif. Upgrade dijalankan saat resource mencukupi.",
                "%1 active targets. Upgrades run when resources suffice."},
    Translation{"MELATI / CONTROL CENTER", "MELATI / CONTROL CENTER"},
    Translation{"Dashboard 2.0", "Dashboard 2.0"},
    Translation{"Kendalikan farming dan pantau hasil dalam satu tempat.", "Control farming and monitor results in one place."},
    Translation{"DURASI", "DURATION"},
    Translation{"ATTACK", "ATTACKS"},
    Translation{"WALL TOTAL", "TOTAL WALLS"},
    Translation{"RECOVERY", "RECOVERY"},
    Translation{"Mode Operasi", "Operating Mode"},
    Translation{"Pilih kegiatan utama yang dijalankan bot.", "Choose the bot's main activity."},
    Translation{"FARM + AUTO UPGRADE", "FARM + AUTO UPGRADE"},
    Translation{"FARM ONLY", "FARM ONLY"},
    Translation{"RANK BATTLE", "RANK BATTLE"},
    Translation{"Mainkan Rank terlebih dahulu; mode lanjutan aktif setelah Rank selesai.",
                "Play Rank first; the next mode starts after Rank ends."},
    Translation{"Farming berjalan bersamaan dengan upgrade otomatis yang diaktifkan di bawah.",
                "Farming runs alongside the automatic upgrades enabled below."},
    Translation{"Hanya farming. Semua target upgrade disimpan tetapi tidak dijalankan.",
                "Farming only. Upgrade targets are saved but not executed."},
    Translation{"SETELAH RANK SELESAI", "AFTER RANK"},
    Translation{"LANJUT FARM ONLY", "CONTINUE FARM ONLY"},
    Translation{"LANJUT FARM + UPGRADE", "CONTINUE FARM + UPGRADE"},
    Translation{"Target Auto Upgrade", "Auto Upgrade Targets"},
    Translation{"Pilih jenis upgrade. Wall hanya memakai Upgrade More.",
                "Select upgrade types. Wall uses Upgrade More only."},
    Translation{"Target di bawah akan digunakan setelah Rank beralih ke Farm + Auto Upgrade.",
                "These targets apply after Rank switches to Farm + Auto Upgrade."},
    Translation{"Toggle ON berarti jenis upgrade tersebut diizinkan saat resource mencukupi.",
                "An enabled toggle allows that upgrade type when resources suffice."},
    Translation{"Wall · Upgrade More", "Wall · Upgrade More"},
    Translation{"Pengaturan threshold, prioritas resource, timing, dan flow ada di Tools > Automation.",
                "Thresholds, resource priority, timing and flows are in Tools > Automation."},
    Translation{"PENGATURAN TAMBAHAN   ▾", "ADVANCED SETTINGS   ▾"},
    Translation{"PENGATURAN TAMBAHAN   ▴", "ADVANCED SETTINGS   ▴"},
    Translation{"Opsi ini tidak mengubah mode operasi atau target upgrade.",
                "These options do not change the operating mode or upgrade targets."},
    Translation{"Spell Drop", "Spell Drop"},
    Translation{"Event setelah Home", "Event after Home"},
    Translation{"Popup Pertempuran", "Battle Popup"},
    Translation{"Ingat Posisi Window", "Remember Window Position"},
    Translation{"DEVELOPER OFFLINE", "DEVELOPER OFFLINE"},
    Translation{"LOCAL · NO LICENSE SERVER", "LOCAL · NO LICENSE SERVER"},
    Translation{"&Ya", "&Yes"},
    Translation{"&Tidak", "&No"}
};

UiLanguage::Language g_language = UiLanguage::Language::Indonesian;
UiLanguage::Skin g_skin = UiLanguage::Skin::Command;
QString g_settingsPath;
bool g_applying = false;

bool saveUiSettings()
{
    if (g_settingsPath.isEmpty())
        return false;

    QJsonObject root;
    QFile existing(g_settingsPath);
    if (existing.open(QIODevice::ReadOnly))
    {
        const QJsonDocument document =
            QJsonDocument::fromJson(existing.readAll());

        existing.close();

        if (document.isObject())
            root = document.object();
    }

    root[QStringLiteral("language")] =
        g_language == UiLanguage::Language::English
            ? QStringLiteral("en")
            : QStringLiteral("id");

    root[QStringLiteral("skin")] = UiLanguage::isCommand() ? QStringLiteral("command")
        : UiLanguage::isOrbit() ? QStringLiteral("orbit") : QStringLiteral("teal_gold");

    QDir().mkpath(
        QFileInfo(g_settingsPath)
            .absolutePath()
    );

    QSaveFile file(g_settingsPath);
    if (!file.open(QIODevice::WriteOnly))
        return false;

    file.write(
        QJsonDocument(root)
            .toJson(QJsonDocument::Indented)
    );

    return file.commit();
}

QString fromUtf8(const char *value)
{
    return QString::fromUtf8(value);
}

QString translatedExact(const QString &value)
{
    for (const Translation &entry : kTranslations)
    {
        const QString indonesian = fromUtf8(entry.indonesian);
        const QString english = fromUtf8(entry.english);
        if (value == indonesian || value == english)
            return g_language == UiLanguage::Language::English ? english : indonesian;
    }
    return value;
}

QString translatedDynamic(QString value)
{
    const auto replace = [&value](const char *from, const char *to)
    {
        value.replace(fromUtf8(from), fromUtf8(to), Qt::CaseSensitive);
    };

    if (g_language == UiLanguage::Language::English)
    {
        value.replace(QRegularExpression(QStringLiteral("^Varian (\\d+)$")), QStringLiteral("Variant \\1"));
        value.replace(QRegularExpression(QStringLiteral("^(\\d+) dari (\\d+) aset$")),QStringLiteral("\\1 of \\2 assets"));
        value.replace(QRegularExpression(QStringLiteral("^(\\d+) aset tersedia untuk lineup\\.$")),QStringLiteral("\\1 assets available for your lineup."));
        replace("Per profil · Tekan Simpan untuk menerapkan.", "Per profile · Press Save to apply.");
        replace(" · Siap", " · Ready");
        replace(" · Tidak tersedia", " · Unavailable");
        replace("Perangkat:", "Device:");
        replace("Verifikasi:", "Verified:");
        replace("Resolusi ", "Resolution ");
        replace("Lisensi aktif. Berlaku hingga:", "License active. Valid until:");
        replace("Hapus profile '", "Delete profile '");
    }
    else
    {
        value.replace(QRegularExpression(QStringLiteral("^Variant (\\d+)$")), QStringLiteral("Varian \\1"));
        value.replace(QRegularExpression(QStringLiteral("^(\\d+) of (\\d+) assets$")),QStringLiteral("\\1 dari \\2 aset"));
        value.replace(QRegularExpression(QStringLiteral("^(\\d+) assets available for your lineup\\.$")),QStringLiteral("\\1 aset tersedia untuk lineup."));
        replace("Per profile · Press Save to apply.", "Per profil · Tekan Simpan untuk menerapkan.");
        replace(" · Ready", " · Siap");
        replace(" · Unavailable", " · Tidak tersedia");
        replace("Device:", "Perangkat:");
        replace("Verified:", "Verifikasi:");
        replace("Resolution ", "Resolusi ");
        replace("License active. Valid until:", "Lisensi aktif. Berlaku hingga:");
        replace("Delete profile '", "Hapus profile '");
    }
    return value;
}

void translateWidget(QWidget *widget)
{
    if (!widget)
        return;

    if (!widget->windowTitle().isEmpty())
        widget->setWindowTitle(UiLanguage::translate(widget->windowTitle()));
    if (!widget->toolTip().isEmpty())
        widget->setToolTip(UiLanguage::translate(widget->toolTip()));
    if (!widget->statusTip().isEmpty())
        widget->setStatusTip(UiLanguage::translate(widget->statusTip()));
    if (!widget->accessibleName().isEmpty())
        widget->setAccessibleName(UiLanguage::translate(widget->accessibleName()));

    if (widget->property("uiLiteral").toBool()) return;
    if (auto *label = qobject_cast<QLabel *>(widget))
        label->setText(UiLanguage::translate(label->text()));
    else if (auto *button = qobject_cast<QAbstractButton *>(widget))
        button->setText(UiLanguage::translate(button->text()));
    else if (auto *lineEdit = qobject_cast<QLineEdit *>(widget))
        lineEdit->setPlaceholderText(UiLanguage::translate(lineEdit->placeholderText()));
    else if (auto *plainText = qobject_cast<QPlainTextEdit *>(widget))
        plainText->setPlaceholderText(UiLanguage::translate(plainText->placeholderText()));
    else if (auto *groupBox = qobject_cast<QGroupBox *>(widget))
        groupBox->setTitle(UiLanguage::translate(groupBox->title()));

    if(auto *tree=qobject_cast<QTreeWidget *>(widget)) {
        for(int column=0;column<tree->columnCount();++column)
            tree->headerItem()->setText(column,UiLanguage::translate(tree->headerItem()->text(column)));
    }
    if(auto *tabs=qobject_cast<QTabWidget *>(widget)) {
        for(int i=0;i<tabs->count();++i)tabs->setTabText(i,UiLanguage::translate(tabs->tabText(i)));
    }
    auto *combo = qobject_cast<QComboBox *>(widget);
    if(combo && combo->property("uiTranslateEmptyItem").toBool()) {
        const QSignalBlocker blocker(combo);
        for(int i=0;i<combo->count();++i)if(combo->itemData(i).toString().isEmpty())
            combo->setItemText(i,UiLanguage::translate(combo->itemText(i)));
    }
    if (combo && combo->property("uiTranslateItems").toBool())
    {
        const QSignalBlocker blocker(combo);
        for (int index = 0; index < combo->count(); ++index)
            combo->setItemText(index, UiLanguage::translate(combo->itemText(index)));
    }
}

class LanguageEventFilter final : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (!g_applying
            && (event->type() == QEvent::Show || event->type() == QEvent::Polish))
        {
            if (auto *widget = qobject_cast<QWidget *>(object))
                UiLanguage::apply(widget);
        }
        return QObject::eventFilter(object, event);
    }
};
}

void UiLanguage::initialize(const QString &applicationDirectory)
{
    g_settingsPath = QDir(applicationDirectory).filePath(
        QStringLiteral("data/global/ui_settings.json")
    );

    g_skin = Skin::Command;
    QFile file(g_settingsPath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject())
        return;

    const QJsonObject root = document.object();

    g_language = root.value(QStringLiteral("language")).toString() == QStringLiteral("en")
        ? Language::English
        : Language::Indonesian;

    // Earlier builds always used "modern", regardless of the selected appearance.
    const QString theme = root.value(QStringLiteral("skin")).toString();
    if (theme == QStringLiteral("teal_gold")) g_skin = Skin::TealGold;
    if (theme == QStringLiteral("orbit")) g_skin = Skin::Orbit;
}

void UiLanguage::install(QApplication *application)
{
    if (!application || application->property("melatiLanguageFilterInstalled").toBool())
        return;

    application->setProperty("melatiLanguageFilterInstalled", true);
    application->installEventFilter(new LanguageEventFilter(application));
}

UiLanguage::Language UiLanguage::current()
{
    return g_language;
}

bool UiLanguage::isEnglish()
{
    return g_language == Language::English;
}

bool UiLanguage::setCurrent(Language language)
{
    g_language = language;
    return saveUiSettings();
}

UiLanguage::Skin UiLanguage::skin()
{
    return g_skin;
}

bool UiLanguage::isCommand()
{
    return g_skin == Skin::Command;
}

bool UiLanguage::isOrbit()
{
    return g_skin == Skin::Orbit;
}

bool UiLanguage::setSkin(Skin skin)
{
    g_skin = skin;
    return saveUiSettings();
}

QString UiLanguage::translate(const QString &value)
{
    return translatedDynamic(translatedExact(value));
}

void UiLanguage::apply(QWidget *root)
{
    if (!root || g_applying)
        return;

    g_applying = true;
    translateWidget(root);
    const auto children = root->findChildren<QWidget *>();
    for (QWidget *child : children)
        translateWidget(child);
    g_applying = false;
}
