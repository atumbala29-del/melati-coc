# Melati · Orbit

Orbit menempatkan navigasi di atas dan kontrol profil di bawah. Tema ini memakai latar biru gelap, aksen sian untuk aksi utama dan ungu untuk pilihan aktif. Gambar planet dan cincin dibuat dengan QPainter. Setiap halaman menyimpan gambar sesuai ukuran dan skala layar sehingga tidak memerlukan animasi, timer atau layanan tambahan.

![Dashboard Orbit](../../preview/orbit_20261213/dashboard.png)

## Pilihan tema

Pemilih tema berada di kanan bawah pada Orbit dan di atas pemilih bahasa pada [Teal Gold](TEAL_GOLD_SPEC.md#native-previews). Ketika sesi berhenti, pilihan langsung berlaku tanpa membuka ulang aplikasi. Halaman aktif, filter log, Lineup dan profil yang dipilih tetap sama. Memilih tema tidak menjalankan perintah Muat atau Simpan untuk profil.

Aplikasi menyimpan pilihan di `data/global/ui_settings.json` bersama bahasa. Nilai `orbit` membuka Orbit dan `teal_gold` membuka Teal Gold. Instalasi baru dan konfigurasi lama dengan nilai `modern` atau `classic` membuka [Command](COMMAND.md). Pengaturan ini berlaku untuk semua profil.

## Halaman dan kontrol

| Pengaturan | Lineup |
|---|---|
| ![Koneksi, batas resource dan waktu battle](../../preview/orbit_20261213/configuration.png) | ![Susunan pasukan dan pengaturan tiap hero](../../preview/orbit_20261213/lineup.png) |
| **Tools** | **Instances** |
| ![Pustaka aset visual](../../preview/orbit_20261213/tools.png) | ![Kontrol dua emulator](../../preview/orbit_20261213/instances.png) |

### Log Runtime

![Log dengan pencarian dan filter](../../preview/orbit_20261213/log.png)

## Tampilan ringkas

Pada lebar di bawah 900 piksel, nama keenam menu tetap terlihat sementara ikon navigasi disembunyikan. Pada tinggi di bawah 650 piksel, navigasi dan header lebih pendek. Formulir penambahan aset bisa digulir dengan pencarian dan tombol tambah tetap terlihat.

| Lineup · 740 × 520 | Tambah Aset · 740 × 520 |
|---|---|
| ![Pengaturan hero dalam jendela ringkas](../../preview/orbit_20261213/lineup_compact.png) | ![Formulir aset dalam bahasa Inggris](../../preview/orbit_20261213/asset_form_compact.png) |

## Lingkungan pratinjau

Tangkapan layar berasal dari aplikasi Developer Offline di Linux dengan Qt 6.8.2 dan data contoh. Profil, ikon Lineup dan aset pada gambar merupakan data uji. Kedua sesi dalam keadaan berhenti. Resolusi normal 1024 × 740 dan ringkas 740 × 520 memakai skala 100% di galeri ini. Pengujian tambahan memakai skala Qt 125% dan 150%. Tampilan akhir Windows dan sesi langsung MEmu belum diuji.
