# MELATI v1.0.0 — Product Requirements, Progress & Roadmap

**Dokumen utama proyek** | Developer Offline | Status per 14 Desember 2026

**Baseline fitur** · [05ec09e](https://github.com/atumbala29-del/melati-coc/commit/05ec09e92f3ac23f6cb3247bca41d02cd9691c87)

**Pratinjau** · [Command](docs/design/COMMAND.md) · [Orbit](docs/design/ORBIT.md) · [Teal Gold](docs/design/TEAL_GOLD_SPEC.md#native-previews)

**Repository:** Private, source only, branch main. Build dan pengujian Windows/MEmu dilakukan di PC lokal.

Dokumen ini menggantikan README historis di root repository. Status **Implemented** berarti perubahan source tersedia, bukan bukti bahwa build MSVC atau pengujian emulator terbaru telah lulus. Jangan mengubah status menjadi **Verified** tanpa bukti pengujian lokal.

## 1. Product requirements (PRD)

### Tujuan
Melati adalah aplikasi Windows native C++/Qt untuk mengatur otomasi CoC melalui MEmu/ADB. Fokus pengembangan adalah stabilitas sesi, pengaturan yang fleksibel, tampilan konsisten, dan efisiensi CPU/RAM pada satu PC yang menjalankan hingga dua emulator.

### Prinsip dan batasan
- Pertahankan fungsi yang sudah ada; perubahan harus terukur, terisolasi dan tidak merusak profil lama.
- Prioritaskan efisiensi resource sebelum penambahan fitur. Smart Deployment 2.0 ditunda, karena verifikasi tambahan berpotensi meningkatkan delay dan CPU.
- Tetap native Qt Widgets, OpenCV, ADB dan Tesseract lokal. Hindari WebView, animasi berat, thread/polling yang tidak diperlukan dan dependency baru tanpa evaluasi.
- GitHub menyimpan source, dokumentasi, resource UI dan fixture tes yang sudah ada; tidak menyimpan data pengguna, cache lisensi, toolchain atau hasil build. Tidak menjalankan GitHub Actions untuk kompilasi.
- Developer Offline adalah edisi pengembangan pribadi yang terpisah dari Public. Pertahankan mekanisme lisensi dan hardening Public; jangan menonaktifkan gating edisi Public.
- Gunakan dalam lingkungan dan sesuai aturan layanan yang mengizinkan otomasi. Melati bukan jaminan bahwa otomasi di layanan pihak ketiga diizinkan.

### Functional requirements

| ID | Requirement | Kondisi source saat ini |
|---|---|---|
| FR-01 | Dashboard, profile, bahasa ID/EN, save/load/new/delete dan autosave | Implemented · Command, Orbit dan Teal Gold |
| FR-02 | Farming, Upgrade + Farm, Rank dan After Rank; dynamic/custom flow dan legacy battle | Implemented |
| FR-03 | Lineup per profil: troop, hero, spell, jumlah, drag-and-drop, timing | Implemented |
| FR-04 | Hero Skill trigger FLOW/after spells, jumlah klik dan jeda per hero | Implemented |
| FR-05 | Worker gate opsional, Wall Upgrade More, Building/Hero/Troops dan Event After Home | Implemented |
| FR-06 | Tools global: visual assets, role, flow, recovery, resolution, automation timing | Implemented |
| FR-07 | Battle Popup dengan interval scan, cooldown dan prioritas per variant | Implemented |
| FR-08 | MEmu native zoom, Ctrl+Wheel custom center dan Custom Pinch | Implemented; Custom Pinch experimental |
| FR-09 | Dual Instance, start/stop independen, log dan session counters | Implemented |
| FR-10 | Auto Restart dengan reset setelah battle berhasil; Remember Window Position | Implemented; verifikasi lokal terbaru belum tercatat |
| FR-11 | Resource OCR Single Pass, cache visual, screenshot ADB efisien | Implemented; benchmark belum tersedia |
| FR-12 | Tampilan semua halaman dan pergantian tema tanpa memuat ulang profil | Implemented · Command, Orbit dan Teal Gold. Target 0,98 pada area statis Dashboard masih terbuka (CP-12) |

### Non-functional requirements
- Dua runtime tetap terisolasi per device dan profil; Tools global terkunci selama salah satu runtime aktif.
- STOP dan recovery harus tetap bekerja; tidak mengulang aksi yang sudah berhasil secara membabi buta.
- Pertahankan backward compatibility konfigurasi dan penyimpanan atomik. Penghapusan data pengguna tidak menjadi bagian update source.
- Seluruh fitur baru wajib memiliki tes regresi yang relevan dan catatan keterbatasan; pemeriksaan source tidak menggantikan native build/GUI test.

## 2. Arsitektur dan konfigurasi

| Bagian | Scope |
|---|---|
| Dashboard | Mode, target upgrade, spell mode, event: per profil; Battle Popup dan Remember Window Position adalah pengecualian global |
| Settings | ADB path/port, resolution, loot threshold, pengaturan koneksi: per profil |
| Lineup | Urutan, asset, qty, hero skill trigger/clicks/delay dan spell delay: per profil |
| Tools | Automation, worker gate, visual assets, roles, flow, recovery, resolution: global |
| Runtime | Dua worker independen, menggunakan konfigurasi saat START |
| UI | Enam halaman memakai Qt Widgets dengan dua tema yang berbagi kontrol dan konfigurasi. Aset UI terpisah dari template vision pengguna |

Struktur utama:
- src/core/ — runtime, battle, OCR, vision, profile, asset dan store konfigurasi.
- src/pages/ dan src/widgets/ — halaman dan komponen native Qt.
- src/themes/ serta src/resources/themes/ — theme, token dan aset UI.
- docs/design/ — [spesifikasi desain](docs/design/TEAL_GOLD_SPEC.md) dan [manifest aset](docs/design/ASSETS.md).
- tests/ — tes source, C++ dan fixture; preview/ — referensi visual historis.
- tools/Build-DeveloperOffline.ps1 — builder lokal.
- data/ — data runtime lokal, di luar Git.

Data profil berada di data/profiles.json; konfigurasi Tools di root key global_tools_automation dan data/global/. Migrasi Tools global lama menyimpan cadangan profiles.json.before-global-tools.bak sebelum mengadopsi konfigurasi dari profil aktif terakhir. Pengaturan lama tidak dihapus secara otomatis.

## 3. Progress dan checkpoint historis

| Checkpoint | Pencapaian | Referensi | Status |
|---|---|---|---|
| CP-01 | Baseline: dual instance, Tools global, Worker opsional, Wall Upgrade More, Lineup drag, Single Pass OCR dan Wall Home cleanup | [54129bb](https://github.com/atumbala29-del/melati-coc/commit/54129bbac49fcd6c345fe02e897ca65c9eaf7cce) | Implemented |
| CP-02 | ADB screenshot langsung, shared visual cache 16 MiB/256 template, OCR stdin dan satu thread OpenCV | [360ea1a](https://github.com/atumbala29-del/melati-coc/commit/360ea1a111d00d9435810e9d50af5f31c77fcedc) | Implemented |
| CP-03 | Custom Pinch empat titik dan perbaikan konflik macro Qt slots | [a8d0004](https://github.com/atumbala29-del/melati-coc/commit/a8d0004f7ea66c54d1748710696b3e713f534590), [736d207](https://github.com/atumbala29-del/melati-coc/commit/736d207efc074db08a423c85b911bd8034bdb9a0) | Experimental |
| CP-04 | Battle Popup Throttle, elapsed-time wait, prioritas per variant | [8503739](https://github.com/atumbala29-del/melati-coc/commit/850373908336063799cbae89f0151595d433b515), [2ff081d](https://github.com/atumbala29-del/melati-coc/commit/2ff081df1803e2a22b9e38973b46cdd3556b2da8) | Implemented |
| CP-05 | Auto Restart dihitung berturut-turut dan reset setelah completed battle | [01fa17b](https://github.com/atumbala29-del/melati-coc/commit/01fa17bb89c579f2515f5b9e7bf5168c5c4a6a95) | Implemented |
| CP-06 | Teal Gold design system, 32 ikon, aset PNG dan komponen Qt | [0894eda](https://github.com/atumbala29-del/melati-coc/commit/0894eda3428766c7aae1ce707b18ae505607811e) | Implemented |
| CP-07 | Main Window, sidebar, Dashboard Teal Gold | [1cff733](https://github.com/atumbala29-del/melati-coc/commit/1cff733105571f0b2fbb60b2493b1e04f21122cc), [d879f1d](https://github.com/atumbala29-del/melati-coc/commit/d879f1dfdd17bbf47cbee73d3d09b3479cbb52d1) | Implemented; visual acceptance pending |
| CP-08 | Remember Window Position: native geometry, startup guard, save sebelum shutdown | [189ba26](https://github.com/atumbala29-del/melati-coc/commit/189ba267ea242fbfe20f33a4caf84cf5b195853a) | Implemented |
| CP-09 | Hero Skill repeat count dan inter-click delay per hero | [1ad3484](https://github.com/atumbala29-del/melati-coc/commit/1ad3484e13b467870a4cb4a08fcd35d79895bd85) | Implemented |
| CP-09 · Timing | Klik skill berulang per hero berjalan tanpa menahan spell | [05ec09e](https://github.com/atumbala29-del/melati-coc/commit/05ec09e92f3ac23f6cb3247bca41d02cd9691c87) | Implemented · pengujian MEmu masih terbuka |
| CP-10 | Konsolidasi README/PRD/roadmap dan builder dokumentasi | [88d2f1f](https://github.com/atumbala29-del/melati-coc/commit/88d2f1f699de2c397e49a937b931b1e15cfd71c0) | Implemented |
| CP-13 | Teal Gold untuk enam halaman, 12 bagian Tools dan dialog | [e73b601](https://github.com/atumbala29-del/melati-coc/commit/e73b601340545cc6c7e78662f0b880506cdb2287) · [Pratinjau](docs/design/TEAL_GOLD_SPEC.md#native-previews) | Implemented · pengujian Windows masih terbuka |
| CP-13 · Orbit | Tema alternatif, navigasi horizontal, kontrol profil di bawah dan pilihan tema tersimpan | [182db24](https://github.com/atumbala29-del/melati-coc/commit/182db248bb92c9d7b83458b7936e7439c3ace35d) · [Pratinjau](docs/design/ORBIT.md) | Implemented · pengujian Windows masih terbuka |
| CP-13 · Command | Tema bawaan, sidebar, panel neon dan kontrol Dashboard responsif | [778a0dc](https://github.com/atumbala29-del/melati-coc/commit/778a0dc4ad0fe7ccc8f49dc42ba5473d1f6d865a) · [Pratinjau](docs/design/COMMAND.md) | Implemented · pengujian Windows masih terbuka |

### CP-13 · Command

Tema [Command](docs/design/COMMAND.md) mencakup enam halaman, 12 bagian Tools dan dialog terkait. Pengujian Developer Offline di Linux menggunakan Qt 6.8.2 dan data contoh. Seluruh 1.735 pemeriksaan otomasi dan UI, 85 pemeriksaan Scroll dan Wall Flow, 23 skrip Python, 91.520 kombinasi Lineup serta pengujian pembacaan resource lulus. Pengujian tampilan mencakup bahasa Indonesia dan Inggris pada skala Qt 100%, 125% dan 150%. CP-11 dan CP-12 masih terbuka.


### CP-13 · Orbit

[182db24](https://github.com/atumbala29-del/melati-coc/commit/182db248bb92c9d7b83458b7936e7439c3ace35d) menambahkan tema Orbit pada keenam halaman, 12 bagian Tools dan dialog. Orbit memindahkan navigasi ke atas dan kontrol profil ke bawah. Teal Gold tetap tersedia. Formulir Tambah Aset kini dapat digulir di jendela ringkas. Tidak ada perubahan pada logika otomasi, OCR, ADB, skema profil atau validasi lisensi.

- Build Developer Offline di Linux menggunakan Qt 6.8.2, GCC dan OpenCV 4.10.0. Pengujian mencakup bahasa Indonesia dan Inggris pada 740 × 520 dan 1024 × 740. Orbit diuji dengan skala Qt 100%, 125% dan 150%. Teal Gold diperiksa kembali pada skala 100%.
- Lulus 23 skrip Python, 1.193 pemeriksaan otomasi dan UI, 85 pemeriksaan scroll dan Wall Flow, tes pembacaan resource dan 91.520 kombinasi urutan Lineup. Uji OCR memakai model Inggris `tessdata_best`.
- Perpindahan tema mempertahankan halaman aktif, pilihan profil yang belum dimuat, filter log dan susunan Lineup. [Delapan pratinjau Orbit](docs/design/ORBIT.md) memakai data contoh.
- Pengujian Windows/MSVC, MEmu, monitor fisik dan edisi Public masih terbuka. Orbit memakai desain tersendiri. Perbandingan dengan mockup awal tetap berlaku untuk Teal Gold.

### CP-13 · Hasil pengujian Teal Gold sebelumnya

- Dashboard menyesuaikan susunan kartu dengan lebar jendela. Pengaturan memisahkan koneksi, batas loot, biaya Wall dan waktu battle. Lineup menampilkan jumlah tiap jenis unit, pengaturan skill hero dan jeda spell per baris.
- Tools mempertahankan 12 tujuan menu dan pengaturan global. Pengelompokan Timing, editor flow, Aset Visual, Recovery dan dialog memakai tema yang sama. Dua nilai radius zoom lama tetap tersimpan tanpa menutupi tab Otomasi.
- Instances memisahkan profil, port ADB, durasi, penghitung dan kontrol tiap sesi. Log membedakan sesi kosong, jeda dan hasil filter kosong. Pesan tampilan tidak ikut disalin atau diekspor.
- Build pengujian Developer Offline berhasil di Linux dengan Qt 6.8.2, GCC dan OpenCV 4.10.0. Pemeriksaan Qt offscreen mencakup bahasa Indonesia dan Inggris, ukuran 740 × 520 serta 1024 × 740, pada skala 100%, 125% dan 150%. Seluruh halaman dan bagian Tools muat tanpa gulir horizontal pada data uji. Pratinjau memakai profil dan aset contoh.
- Lulus 23 skrip Python, 715 pemeriksaan otomasi dan UI, 85 pemeriksaan scroll dan Wall Flow, tes pembacaan resource serta 91.520 kombinasi urutan Lineup. Angka sintetis `5/5` tidak terbaca konsisten dengan model Tesseract bawaan Linux. Seluruh pemeriksaan lulus dengan model bahasa Inggris `tessdata_best`. Logika OCR tetap sama.
- Uji Windows/MSVC, MEmu, lisensi edisi Public, DPI monitor fisik dan perbandingan SSIM dengan mockup belum dilakukan. CP-11 dan CP-12 masih terbuka.

## 4. Panduan fitur saat ini

### Tema

Command menjadi tampilan awal untuk instalasi baru dan konfigurasi yang belum menyimpan pilihan tema. Pilihan Orbit dan Teal Gold yang sudah tersimpan tetap berlaku. Pemilih tema tersedia saat runtime berhenti di sidebar Command atau Teal Gold dan di kanan bawah Orbit. Pilihan langsung berlaku dan tersimpan bersama bahasa dalam `data/global/ui_settings.json` untuk semua profil.

### Dual Instance
Buka dua MEmu secara manual. Siapkan dua profil berbeda dengan port ADB aktual yang berbeda. Pilih profil utama dan profil kedua melalui Instances (Ctrl+6); START ALL menjadwalkan startup kedua setelah 1,5 detik. STOP ALL juga membatalkan start yang masih antre. Log utama ada di Log, log kedua di Instances. Jangan gunakan dua proses Melati pada device yang sama. Stop kedua runtime sebelum mengubah Tools atau profil/Lineup. Wall total tersimpan per profil; attack counter adalah jumlah battle yang mulai, bukan kemenangan; wall counter berdasarkan perintah pembayaran yang dikirim, bukan konfirmasi server.

### OCR dan Upgrade
Home/Enemy resource OCR menggunakan satu screenshot dan maksimal dua proses Tesseract (satu per resource), tanpa voting/recapture. OCR menggunakan PNG via stdin; confidence untuk diagnostik, bukan cutoff resource. Nilai kosong/malformed berbeda dari nol. Error Enemy OCR diteruskan ke Next; error Home OCR melewati upgrade Wall. Batas defensif resource Enemy 50.000.000 bukan batas resmi game. Tools > Resolution Setup > Diagnostics menyediakan pengujian crop sesuai resolusi.
Worker Check default ON, berlaku global di Tools > Automation > Workers. Builder dipakai Wall/Building/Hero, Research untuk Troops. Atur aset indikator dan crop angka tersedia/total, tes dan simpan. OFF melewati worker OCR, tetapi tidak menghilangkan validasi target dan pembayaran.
Wall hanya menggunakan Upgrade More. Flow memilih worker/target, menutup popup sesuai konfigurasi, dan membaca harga Gold/Elixir pada frame yang relevan. Harga RED/UNKNOWN tidak dianggap tombol pembayaran aktif. Warna dan crop disetel di Tools > Automation > Upgrade More. Wall cleanup mencari Home/Attack dan role Close Popup atau Exit Game Cancel; tidak mengirim Back buta. Jika Home tidak dapat dipastikan, runtime berhenti aman.

### Battle Popup dan timing
Tools > Automation > Timing > Battle Popup interval scan: 2,0 detik default (0,5–10). Scan normal menunggu interval setelah pemeriksaan sebelumnya selesai; cooldown per watcher; scan berantai setelah klik nyata, guard 10 aksi. Delay battle dihitung berdasarkan waktu aktual. Scan yang lambat masih dapat mengganggu delay pendek. Aset Battle Popup memiliki Priority 1–99 per gambar, termasuk Primary. Angka kecil menang; confidence tertinggi memutuskan jika priority sama. Semua gambar lama default Priority 1; Set Primary tidak mengubah priority.
Legacy Wave timing default: select 250 ms, drop 160 ms, group 300 ms, 4 drop/grup. Konfirmasi ADB tidak membuktikan bahwa aksi diproses game.

### Hero Skill (Lineup)

Klik pertama mengikuti HERO_SKILL di FLOW, timer legacy, atau jumlah spell yang sudah turun jika nilai after-spells positif. Setiap hero memiliki pengaturan 1–10 klik (bawaan 1) dan jeda 0–10 detik dengan langkah 0,1 detik (bawaan 0,5). Profil lama tetap berlaku.

Jeda hanya mengatur klik berikutnya untuk hero yang sama. Spell tetap turun sesuai pengaturan Lineup. Saat jadwal klik tiba, bot menyelesaikan aksi pilih dan turunkan spell serta memprioritaskan popup sebelum mengirim klik. Aksi ADB yang lambat dapat menggeser waktu klik. Bot menghitung jeda berikutnya sejak klik berhasil sehingga klik yang terlambat tidak menumpuk. Pemicu duplikat diabaikan setelah klik pertama berhasil. STOP dan akhir battle membatalkan sisa klik.

**Uji 14 Desember 2026** · Pada simulasi ADB di Linux dengan 3 klik Barbarian berjarak 10 detik setelah spell pertama dan jeda spell 0,5 detik, selang antara spell pertama dan kedua turun dari 20,574 menjadi 0,562 detik. Pada uji 40 spell, klik kedua dan ketiga masuk setelah spell ke-18 dan ke-36. Seluruh 1.750 pemeriksaan otomasi dan UI, 85 pemeriksaan Scroll dan Wall Flow, 91.520 kombinasi Lineup, uji pembacaan resource dan 23 skrip Python lulus. Pengujian OCR memakai model Inggris `tessdata_best`. Pengujian Windows dan MEmu masih terbuka.

### Zoom
MEmu Native tetap default. Ctrl+Wheel memilih pusat dari screenshot dan menggunakan mouse Windows. Custom Pinch masih experimental: pilih 4 titik A-start, A-end, B-start, B-end yang bergerak mendekat dan tidak bersilangan, lalu tes satu gesture pada setiap emulator sebelum digunakan. Koordinat relatif; rotasi mapping 0/1/2/3; durasi dan pengulangan configurable. Memerlukan tepat satu touchscreen direct Protocol B dengan dua slot dan input node yang writable via ADB. Tidak mengubah root/permission otomatis; tidak memakai dua swipe biasa. Waktu aktual dapat lebih lama akibat overhead sendevent. Jika tidak kompatibel, pilih metode native secara manual.

### Recovery dan posisi jendela
Home Flow Retry berbeda dari Recovery Dashboard dan Auto Restart. Auto Restart default 3 (0–20), dihitung berturut-turut pada alur battle normal; reset setelah siklus selesai, bukan sekadar game berhasil dibuka. Recovery Dashboard tetap akumulatif. Remember Window Position menyimpan native Qt geometry dan fallback rectangle di data/global/window_state.json; simpan sebelum shutdown worker, jangan simpan startup/minimized geometry. Validasi restore lintas monitor dan DPI masih perlu dilakukan.

## 5. Roadmap — target berikutnya

CP-13 dikerjakan lebih awal sesuai prioritas redesign. Penerimaan rilis tetap menunggu build Windows dan verifikasi visual CP-11 serta CP-12.

| Prioritas | Checkpoint berikutnya | Target / exit criteria | Status |
|---|---|---|---|
| P0 | CP-11 Local build dan regression gate | Build Developer Offline berhasil; tidak ada error compile/link; EXE lokal dapat dibuka; data lama tetap utuh | Pending |
| P0 | CP-12 Visual parity Dashboard | Bandingkan screenshot Qt dengan mockup pada ukuran/DPI sama; target SSIM >=0,98 pada area statis yang disepakati + inspeksi manual; tidak ada overlap, clipping atau kontrol hilang | Pending |
| P1 | CP-13 UI consistency | Periksa tampilan, fokus keyboard, kunci kontrol saat runtime dan aksesibilitas pada Windows dengan dua emulator | Implemented · verifikasi lokal tertunda |
| P1 | CP-14 Resource baseline | Ukur CPU/RAM per proses dan total, latency ADB/vision/OCR, waktu deployment dan peak memory pada 1 dan 2 emulator | Pending |
| P1 | CP-15 Resource optimization | Evaluasi screenshot reuse yang aman, ROI, adaptive polling dan cache. Target awal usulan: CPU turun >=15% dari baseline pada workload sama, RAM tidak naik >5%, tanpa penurunan akurasi atau stabilitas | Proposed |
| P1 | CP-16 Stability soak | Target usulan: 8 jam dual-instance tanpa crash, cross-device input atau pertumbuhan RAM tidak terkendali; STOP dan recovery tetap berfungsi | Proposed |
| P2 | CP-17 Native OCR feasibility | Profiling Tesseract proses eksternal; pertimbangkan API C++ persistent/in-memory hanya bila dependency lokal dan pengukuran membuktikan manfaat | Deferred until benchmark |
| P2 | CP-18 Diagnostics ringan | Reuse log dan timer yang ada; statistik latency, alasan error, bounded optional debug artifacts; tidak ada polling tambahan default | Proposed |
| P3 | CP-19 Smart Deployment 2.0 | Ditunda sesuai keputusan produk; jangan menambah scan deployment pada fase efisiensi | Deferred |

### Checklist penerimaan release

- [ ] Windows MSVC/Qt Developer Offline build berhasil pada source terbaru.
- [ ] Smoke test start/stop/attack, mode, profile CRUD dan round-trip config.
- [ ] OCR Home/Enemy pada crop aktual: nol valid, angka salah/kosong ditangani sesuai flow.
- [ ] Uji worker ON/OFF, Wall Add/Remove, pembayaran dan Home cleanup.
- [ ] Uji Battle Popup OFF/ON, throttle dan priority saat beberapa variant tampil.
- [ ] Uji Hero Skill 1/2/3 klik, delay berbeda, trigger after-spells dan STOP. Pastikan spell tetap turun saat Barbarian diklik 3 kali dengan jeda 10 detik di MEmu.
- [ ] Uji Auto Restart gagal berturut-turut dan reset setelah completed battle.
- [ ] Uji Remember Window Position close/reopen, resize, maximize, minimize, monitor berbeda.
- [ ] Uji kedua emulator, port berbeda, log/counter independen, START ALL/STOP ALL dan runtime lock.
- [ ] Uji Custom Pinch pada MEmu yang kompatibel; metode native tetap tersedia.
- [ ] Uji pergantian tema, profil yang belum dimuat, pemulihan tema setelah restart dan kunci kontrol selama runtime aktif.
- [ ] Ambil screenshot tiap halaman pada Windows dengan DPI 100/125/150%, ukuran default dan compact. Bandingkan hasilnya dengan referensi.
- [ ] Rekam baseline dan hasil benchmark resource/soak test; tidak ada regresi yang belum diterima.

Checklist di atas belum diklaim lulus untuk HEAD saat ini. Simpan hasil dengan commit SHA, versi emulator, resolusi, spesifikasi PC, durasi, log/screenshot yang sudah disanitasi dan expected vs actual. Jangan commit data atau screenshot pribadi pengguna.

## 6. Build dan update lokal

1. Tutup MelatiDeveloper.exe; backup data lokal di luar repository.
2. Update source ke D:\Melati COC (git pull jika folder tersebut repository; jika tidak, ekstrak ZIP source dari GitHub dan overwrite file source). Pertahankan data, tools\vcpkg, tesseract, logo.png dan logo.ico lokal.
3. Siapkan toolchain lokal yang sudah digunakan: Visual Studio 2022 Build Tools, CMake, Qt6 Widgets, OpenCV via vcpkg x64-windows-v143, dan Tesseract dengan eng.traineddata.
4. Jalankan BUILD_DEVELOPER_OFFLINE.bat. Builder membuat staging, memakai data instalasi Developer yang ada jika tersedia, dan mempertahankan backup output sebelumnya.
5. Buka D:\Final Bot Developer\MelatiDeveloper.exe (default; dapat berubah melalui MELATI_DEVELOPER_OUTPUT). Log build berada di logs\developer\<runId>\compile.log. Jangan pakai APPLY_AND_BUILD.bat untuk Developer Offline; itu jalur Public lama.

~~~bat
git pull origin main
BUILD_DEVELOPER_OFFLINE.bat
~~~

Repository tidak berisi SDK atau data yang diperlukan untuk menghasilkan EXE langsung. GitHub hanya untuk source; kompilasi tetap lokal. Download source dari [main.zip](https://github.com/atumbala29-del/melati-coc/archive/refs/heads/main.zip) membutuhkan akses repository.

## 7. Quality gate dan pemeliharaan dokumen

Tes source tersedia di tests/test_*.py dan test_visual_rules.py; tes C++ dan visual fixture juga dipertahankan. Jalankan tes lokal yang relevan, kemudian native build dan pengujian runtime. Jangan menyatakan PASS berdasarkan keberadaan script saja. Catatan VERIFICATION_*, CHANGESET_*, SOURCE_SHA256SUMS.txt dan RELEASE_NOTES lama adalah artefak historis, bukan bukti/checksum untuk HEAD terbaru. Spesifikasi desain dan README fixture/preview tetap dipertahankan karena konteksnya khusus.

Setiap perubahan berikutnya: catat commit, scope, fitur yang terdampak, hasil tes nyata, keterbatasan, dan status checkpoint di README.md ini. Gunakan status Proposed / In progress / Implemented / Verified / Deferred. Tidak perlu membuat README patch baru. Git history mempertahankan dokumen root sebelumnya.
