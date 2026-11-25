MELATI - LEGACY MASSIVE WAVE PACING - 23 November 2026

MASALAH SEBELUMNYA
Legacy Massive Wave menjalankan banyak perintah input tap berurutan dalam
adbExecuteChain(), dibagi hingga 50 perintah per shell dan TANPA jeda antar tap.
ADB exit code tidak membuktikan tiap deployment diproses game.

PERBAIKAN
- Deploy Wave memakai perintah tap berurutan, diperiksa status ADB tiap tap.
- Setelah memilih slot pasukan ada jeda khusus.
- Antar tap deployment ada jeda khusus.
- Setelah setiap kelompok deployment ada jeda khusus.
- Maksimal drop per grup dapat diatur 1-6, default 4 (sebelumnya 6).
- STOP dapat membatalkan wave di antara perintah dan jeda.
- Tap ADB yang gagal menghentikan wave, tanpa retry buta yang dapat menggandakan pasukan.
- Hero tetap setelah pasukan, dengan dua drop sebagaimana baseline lama.
- Surrender timer dimulai setelah drop pertama dikirim.
- Log menyebut tap dikirim, bukan klaim seluruh pasukan berhasil deployed.

SETTING GLOBAL (MELATI TOOLS GLOBAL UPDATE)
Tools > Automation > Timing:
  Legacy Wave: delay after selecting unit   250 ms (default)
  Legacy Wave: delay between drops          160 ms (default)
  Legacy Wave: pause between groups         300 ms (default)
  Legacy Wave: drops per group              4     (default)

UNTUK EMULATOR LAMBAT
Gunakan select 350ms, drop 250ms, group 400ms, drops/group 3.
Perbesar bertahap sampai tidak ada lagi tap yang terlewat.
Terlalu banyak Extra Click dapat menghasilkan tap tambahan yang tidak perlu.

BATASAN
Suksesnya perintah ADB tidak membuktikan troop berkurang pada UI CoC.
Akurasi final membutuhkan verifikasi game langsung di MEmu, terutama
perubahan slot setelah pasukan habis. Tidak ada auto retry setelah ADB sukses.

INSTALASI
Extract ZIP ke D:\Melati COC, overwrite seluruh source, jangan overwrite data.
Jalankan BUILD_DEVELOPER_OFFLINE.bat. Build MSVC/Qt dan uji MEmu harus
berjalan di Windows pengguna.
