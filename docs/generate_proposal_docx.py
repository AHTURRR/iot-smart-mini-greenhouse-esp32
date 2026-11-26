import os
import sys
import subprocess
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import generate_report_docx as g  # memakai ulang helper gaya tabel/heading
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH

DOCS = g.DOCS_DIR
ASSETS = g.ASSETS_DIR
OUT = os.path.join(DOCS, "Proposal_Prototipe_Awal_Smart_Greenhouse.docx")
OUT_FALLBACK = os.path.join(DOCS, "Proposal_Prototipe_Awal_Smart_Greenhouse_Final.docx")
IMG_PR = os.path.join(ASSETS, "desain_3d_prototipe_tanaman_kecil.png")
IMG_WI = os.path.join(ASSETS, "desain_3d_wiring_breadboard_jumper.png")
IMG_MB = os.path.join(ASSETS, "desain_3d_mode_darurat_prd.png")
IMG_PV = os.path.join(ASSETS, "preview_3d_interaktif.png")


def build():
    doc = Document()
    sec = doc.sections[0]
    sec.page_width, sec.page_height = Cm(21.0), Cm(29.7)
    sec.top_margin = sec.bottom_margin = Cm(2.4)
    sec.left_margin, sec.right_margin = Cm(2.8), Cm(2.4)
    sec.different_first_page_header_footer = True

    hp = sec.header.paragraphs[0]
    hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    r = hp.add_run("Proposal Project Akhir IoT — Penyiraman Tanaman Otomatis & Mini Greenhouse (PRD v2.0)")
    r.font.size = Pt(8.5)
    r.font.color.rgb = RGBColor(100, 116, 139)

    fp = sec.footer.paragraphs[0]
    fp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    r1 = fp.add_run("Halaman ")
    r1.font.size = Pt(9)
    rn = fp.add_run()
    rn.font.size = Pt(9)
    g.add_page_number_to_run(rn)

    # Halaman Sampul
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(48)
    rr = p.add_run("PROPOSAL PROJECT AKHIR\nINTERNET OF THINGS (IoT)")
    rr.bold = True
    rr.font.size = Pt(20)
    rr.font.color.rgb = RGBColor(20, 83, 45)

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(18)
    rr = p.add_run(
        "SISTEM PENYIRAMAN TANAMAN OTOMATIS DAN PEMANTAUAN MINI GREENHOUSE\n"
        "BERBASIS ESP32 DAN ANTARMUKA WEB LOKAL\n"
        "(Prototipe Awal: Trainer Kit ESP32 + Breadboard + Kabel Jumper, Tanpa Servo)"
    )
    rr.bold = True
    rr.font.size = Pt(13)

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(24)
    rr = p.add_run(
        "Acuan Spesifikasi: PRD.md v2.0\n"
        "Batas Pengumpulan: 13 Desember 2026  |  Presentasi: 14 – 26 Desember 2026\n"
        "Media Pengumpulan: https://forms.gle/zSMZjjftbosrUN1Q6"
    )
    rr.font.size = Pt(10)
    rr.font.color.rgb = RGBColor(51, 65, 85)

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(28)
    rr = p.add_run("Disusun oleh: [Isi Nama Kelompok / NIM]\n[Isi Program Studi & Institusi]")
    rr.italic = True
    rr.font.size = Pt(11)

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(36)
    rr = p.add_run(
        "Catatan Kejujuran Teknis: Desain 3D adalah ilustrasi konsep berbasis PRD v2.0 (bukan gambar teknik CAD berskala), "
        "harga komponen tambahan bersifat indikatif, dan rangkaian fisik akan diuji serta dikalibrasi pada tahap perakitan meja."
    )
    rr.italic = True
    rr.font.size = Pt(9)
    rr.font.color.rgb = RGBColor(100, 116, 139)
    doc.add_page_break()

    # BAB I
    g.add_chapter_heading(doc, "BAB I. PENDAHULUAN")
    g.add_body_p(
        doc,
        "Pemeliharaan tanaman secara manual berdasarkan perkiraan jadwal sering menyebabkan tanaman layu akibat keterlambatan penyiraman atau kelebihan air. "
        "Proposal ini merancang prototipe Sistem Penyiraman Tanaman Otomatis dan Pemantauan Mini Greenhouse berbasis All-in-One Trainer Kit ESP32 DevKitC V4 "
        "yang diperluas dengan breadboard eksternal dan kabel jumper menuju satu pot tanaman kecil dan satu gelas/wadah air (15–20 cm). "
        "Data dikirim melalui jaringan Wi-Fi lokal tanpa wajib internet ke halaman Web di HP atau laptop."
    )
    g.add_bullet_p(doc, "Rumusan Masalah: ", "(1) Membaca 5 parameter inti di sekitar tanaman via ESP32 + breadboard/jumper; (2) Menyiram otomatis berdasarkan kelembapan tanah sekaligus memproteksi pompa saat air wadah habis (< 15%); (3) Menampilkan data berkala dan menyediakan kendali AUTO/MANUAL lewat Web lokal tanpa internet.")
    g.add_bullet_p(doc, "Tujuan Project: ", "Membangun prototipe penyiraman otomatis berbasis kelembapan tanah & level air, menyajikan 5 data sensor + satuan & status kondisi sistem dengan pembaruan otomatis 2 detik, menyediakan kendali AUTO/MANUAL (Web & tombol fisik), serta memenuhi seluruh rubrik Project Akhir UAS IoT.")
    g.add_bullet_p(doc, "Cakupan Masuk (Goals): ", "5 parameter inti (kelembapan tanah %, level air %, suhu °C, kelembapan udara % RH, cahaya %), Relay pompa + LED3, proteksi air < 15%, LED2 Grow Light, indikator suhu tinggi LED4 biru, alarm Buzzer + LED1, OLED 0.96\", Button1–4, threshold NVS, dan Web Dashboard lokal.")
    g.add_bullet_p(doc, "Di Luar Cakupan (Non-Goals): ", "Motor Servo SG90 (GPIO 23) tidak dipasang (ENABLE_SERVO = false) karena belum memakai bangunan rumah kaca berjendela mekanis; sensor PIR (GPIO 34), MQ-2 (GPIO 36), dan BME280 dikeluarkan dari alur utama agar fokus penyiraman tajam dan pin GPIO 34 bebas untuk probe Soil Moisture.")

    # BAB II
    g.add_chapter_heading(doc, "BAB II. KESESUAIAN DENGAN KETENTUAN & RUBRIK UAS")
    g.add_styled_table(
        doc,
        ["Butir Soal", "Persyaratan Dokumen Soal", "Implementasi dalam Proposal (PRD v2.0)"],
        [
            ["A", "Sistem IoT ESP32: baca sensor, kirim jaringan, tampil di Web/Android", "ESP32 DevKitC V4 + 5 sensor inti + Web Dashboard HP/Laptop"],
            ["B.1", "ESP32 + tema (termasuk penyiraman tanaman otomatis)", "Penyiraman Tanaman Otomatis & Mini Greenhouse"],
            ["B.2", "Jaringan lokal (hotspot/router); internet tidak wajib", "Mode ganda WIFI_AP_STA: Hotspot + AP SmartGreenhouse-ESP32 (192.168.4.1)"],
            ["B.3", "Antarmuka Web/Android memperbarui data sensor otomatis", "Auto-polling GET /api/status tiap 2 detik tanpa reload"],
            ["B.4", "Mekanisme pengendalian aktuator otomatis & lewat antarmuka", "Mode AUTO berbasis sensor & proteksi air + MANUAL via Web & Button1–4"],
            ["B.5", "Judul, nilai+satuan, status sistem, waktu pembaruan/koneksi", "Header judul, 5 kartu+satuan, banner status warna, jam update & badge koneksi"],
            ["C.1–C.3", "Prototipe berfungsi, kode ESP32 & Web, laporan 6 butir", "Prototipe meja + smart_greenhouse_esp32.ino + web-dashboard/ + laporan UAS"],
            ["D.1–D.5", "Demo koneksi, sensor berubah, data tampil, status & aktuator", "Dipetakan langsung ke 8 skenario uji TC-01 s.d. TC-08 (Bab VI)"],
        ],
        col_widths=[2.0, 6.2, 8.4],
    )
    g.add_body_p(
        doc,
        "Strategi bobot penilaian (100%): Keberfungsian perangkat/sensor/aktuator (25%) dan Integrasi jaringan lokal (25%) diprioritaskan melalui perampingan sensor agar 100% stabil di meja demo dan fitur AP cadangan anti-putus; diikuti Kesesuaian rancangan (15%), Kemudahan antarmuka (15%), Kelengkapan laporan & kode (10%), dan Presentasi/demonstrasi (10%)."
    )

    # BAB III
    g.add_chapter_heading(doc, "BAB III. PERANGKAT KERAS, ALAT MINIMAL & PENGKABELAN")
    g.add_body_p(doc, "A. Komponen Inti Trainer Kit ESP32 V4 (Sudah Tersedia) & Komponen Tambahan Sederhana:")
    g.add_styled_table(
        doc,
        ["Kelompok", "Komponen", "Pin GPIO", "Fungsi & Keterangan"],
        [
            ["Trainer Kit (Ada)", "ESP32 DevKitC V4 (38-Pin)", "—", "Pengendali utama, Wi-Fi lokal, NVS, HTTP Server Port 80"],
            ["Trainer Kit (Ada)", "DHT11 & LDR", "32 / 39", "Suhu (°C), kelembapan udara (% RH), & cahaya (%)"],
            ["Trainer Kit (Ada)", "HC-SR04", "Trig 5 / Echo 18", "Level air wadah 15–20 cm (3–18 cm -> 100%–0%)"],
            ["Trainer Kit (Ada)", "Relay 5V + LED3 Hijau", "19 / 26", "Saklar pompa irigasi (COM/NO) + indikator pompa aktif"],
            ["Trainer Kit (Ada)", "LED2, LED4, Buzzer+LED1", "2 / 27 / 13 & 4", "Grow Light, indikator suhu tinggi (tanpa Servo), & alarm kritis"],
            ["Trainer Kit (Ada)", "OLED 0.96\" & Button1–4", "21/22 & 33/25/14/12", "Tampilan lokal & tombol fisik AUTO/MANUAL serta aktuator"],
            ["Trainer Kit (Ada)", "Potensiometer Onboard", "35 (ADC1)", "Cadangan sensor tanah untuk Mode B Darurat"],
            ["Tambahan Murah", "Breadboard, kabel jumper, pot tanaman kecil, gelas air", "Rel 3.3V / 5V / GND", "Ekstensi akses sensor ke tanaman & wadah air"],
            ["Mode A (Disarankan)", "Probe Soil Moisture Kapasitif + Pompa Mini 5V + Selang + LED 220 ohm", "34 / 19 (COM-NO) / 2", "Estimasi tambahan ± Rp 35.000–85.000 (indikatif)"],
            ["Dinonaktifkan", "Servo SG90, PIR, MQ-2, BME280, 7-Segment", "23 / 34 / 36", "Dikeluarkan sesuai Non-Goals PRD v2.0"],
        ],
        col_widths=[3.0, 5.2, 3.0, 5.4],
    )
    g.add_bullet_p(doc, "Dua Mode Kesiapan Alat: ", "Mode A (Lengkap) memakai probe tanah GPIO 34 + pompa mini 5V; Mode B (Darurat 0 Belanja) memakai potensiometer GPIO 35 + bunyi klik Relay & LED3 sebagai bukti aktuator pompa, sedangkan DHT11 & HC-SR04 tetap membaca tanaman dan air nyata.")

    g.add_body_p(doc, "B. Skema Sambungan Kabel Jumper & Breadboard (Pin-ke-Pin):")
    g.add_styled_table(
        doc,
        ["Fungsi", "Pin ESP32", "Jalur Sambungan via Breadboard & Kabel Jumper"],
        [
            ["Suhu & RH (DHT11)", "GPIO 32", "VCC -> 3.3V, GND -> GND, DATA -> GPIO 32 (dekat daun)"],
            ["Kelembapan Tanah (Probe)", "GPIO 34 (atau Pot 35)", "VCC -> 3.3V, GND -> GND, AOUT -> GPIO 34 (set PIN_POT_SOIL 34, POT_INVERTED true)"],
            ["Cahaya (LDR)", "GPIO 39", "Tetap pada PCB Trainer Kit (ADC1)"],
            ["Level Air (HC-SR04)", "Trig 5 / Echo 18", "VCC -> 5V, GND -> GND; terpasang di bibir gelas menghadap permukaan air"],
            ["Pompa Celup Mini 5V", "GPIO 19 (Relay)", "5V -> COM Relay, NO Relay -> Pompa (+), Pompa (-) -> GND bersama"],
            ["Grow Light Tambahan", "GPIO 2", "GPIO 2 -> Resistor 220 ohm -> LED (+), LED (-) -> GND"],
            ["Motor Servo", "GPIO 23", "Dikosongkan (ENABLE_SERVO = false)"],
        ],
        col_widths=[4.0, 3.8, 8.8],
    )
    g.add_bullet_p(doc, "Aturan Teknis Kritis: ", "Semua sensor analog wajib di ADC1 (GPIO 32–39) saat Wi-Fi aktif; jika pompa 5V memakai powerbank terpisah agar ESP32 tidak reset, GND tetap wajib disatukan; jangan menekan Button4 (GPIO 12) saat boot/upload.")

    # BAB IV
    g.add_chapter_heading(doc, "BAB IV. DESAIN 3D RANGKAIAN PERANGKAT IoT")
    g.add_body_p(doc, "Gambar 3D berikut dibuat langsung dari model interaktif docs/desain_3d_interaktif.html berdasarkan spesifikasi PRD.md v2.0 (ilustrasi konsep, bukan gambar teknik CAD berskala).")
    for path, cap in [
        (IMG_PR, "Gambar 4.1 Desain 3D Rangkaian Utuh Perangkat IoT — Mode A (Lengkap)"),
        (IMG_WI, "Gambar 4.2 Skema 3D Pengkabelan Pin-ke-Pin Breadboard & Kabel Jumper"),
        (IMG_MB, "Gambar 4.3 Desain 3D Mode B Darurat Tanpa Belanja Alat Tambahan"),
        (IMG_PV, "Gambar 4.4 Tampilan Viewer 3D Interaktif (Simulasi TC-04–TC-07)"),
    ]:
        if os.path.exists(path):
            g.add_figure(doc, path, 15.0, cap)

    # BAB V
    g.add_chapter_heading(doc, "BAB V. LOGIKA SISTEM, JARINGAN LOKAL & ANTARMUKA")
    g.add_body_p(
        doc,
        "Sensor dibaca tiap 2 detik (rata-rata 5 sampel ADC). Threshold awal tersimpan permanen di Flash NVS: minSoil = 40%, maxTemp = 31.0 °C, minLight = 35%, batas air minimum = 15%. "
        "Pada mode AUTO: pompa aktif jika tanah < minSoil dan air >= 15%; jika air < 15% pompa dikunci OFF (proteksi pompa kering) dan memicu alarm saat tanah kering; "
        "cahaya < minLight menyalakan LED2; suhu > maxTemp menyalakan LED4 biru (tanpa Servo); suhu >= maxTemp + 2 °C atau (panas + tanah kering) membunyikan Buzzer + LED1 Merah."
    )
    g.add_styled_table(
        doc,
        ["Prioritas", "Kondisi Pemicu", "Level", "Teks Status Sistem (PRD v2.0)"],
        [
            ["1", "Tanah kering (< minSoil) & air habis (< 15%)", "CRITICAL", "KRITIS - Tanah Kering & Air Habis"],
            ["2", "Suhu >= maxTemp + 2°C atau (suhu tinggi & tanah kering)", "CRITICAL", "KRITIS - Suhu Panas & Tanah Kering"],
            ["3", "Tanah kering & cahaya kurang", "ACTIVE", "MENYIRAM & GROW LIGHT AKTIF"],
            ["4", "Tanah kering (air cukup)", "ACTIVE", "MENYIRAM - Tanah Kering"],
            ["5", "Suhu udara > maxTemp", "ACTIVE", "SUHU TINGGI - Peringatan Aktif"],
            ["6", "Cahaya < minLight", "ACTIVE", "GROW LIGHT AKTIF - Cahaya Kurang"],
            ["7", "Mode MANUAL dengan aktuator menyala", "ACTIVE", "KONTROL MANUAL AKTIF"],
            ["8", "Seluruh parameter dalam rentang ideal", "NORMAL", "NORMAL - Tanaman Terpantau Baik"],
        ],
        col_widths=[1.8, 6.2, 2.2, 6.4],
    )
    g.add_bullet_p(doc, "Jaringan Lokal & REST API: ", "Mode WIFI_AP_STA (Hotspot lokal + AP SmartGreenhouse-ESP32 sandi 12345678 di http://192.168.4.1 tanpa internet). Endpoint HTTP Port 80 (JSON + CORS): GET /, GET /api/status, POST/GET /api/control, dan POST/GET /api/threshold.")
    g.add_bullet_p(doc, "Antarmuka Pengguna: ", "Web Dashboard offline-first responsif di HP/laptop (judul, 5 kartu sensor + satuan, banner status warna, jam pembaruan terakhir, grafik real-time, Event Log, ekspor CSV, kontrol AUTO/MANUAL & form threshold) serta layar OLED 0.96\" (8 baris) langsung di board.")

    # BAB VI
    g.add_chapter_heading(doc, "BAB VI. RENCANA PENGUJIAN (TC-01–TC-08) & JADWAL")
    g.add_styled_table(
        doc,
        ["ID Uji", "Butir Soal", "Prosedur Pengujian di Meja Demo", "Kriteria Lulus"],
        [
            ["TC-01", "D.1", "Nyalakan Hotspot & ESP32; cek OLED & Dashboard", "ESP32 dapat IP; dashboard TERHUBUNG; AP aktif"],
            ["TC-02", "D.3", "Diamkan antarmuka Web 10 detik", "Jam pembaruan & grafik bertambah otomatis tiap 2 detik"],
            ["TC-03", "D.2", "Tancapkan probe ke tanah kering lalu siram (atau putar Pot)", "Nilai tanah (%) berubah nyata di OLED & HP"],
            ["TC-04", "D.2, D.5", "Buat tanah < 40% saat air gelas >= 15%", "Relay klik, LED3 ON, pompa menyiram; berhenti saat basah"],
            ["TC-05", "D.2, D.5", "Kurangi air gelas hingga < 15% saat tanah kering", "Pompa terkunci OFF, Buzzer + LED1 ON, status kritis air habis"],
            ["TC-06", "D.2, D.5", "Tutup LDR hingga cahaya < 35%", "LED2 Grow Light ON, status GROW LIGHT AKTIF"],
            ["TC-07", "D.2, D.5", "Hangatkan DHT11 > 31 °C lalu >= 33 °C", "LED4 biru ON (tanpa Servo); >= 33 °C memicu Buzzer + LED1"],
            ["TC-08", "D.4, B.4", "Mode MANUAL, tekan tombol Web HP & Button2–4", "Aktuator merespons; status Web cocok dengan kondisi fisik"],
        ],
        col_widths=[1.6, 1.8, 6.4, 6.8],
    )
    g.add_body_p(
        doc,
        "Tahap kerja selanjutnya: (1) Penyelarasan firmware ESP32, Web Dashboard, dan draf laporan UAS agar seragam dengan PRD.md v2.0; "
        "(2) Perakitan prototipe meja dan kalibrasi sensor; (3) Eksekusi pengujian TC-01 sampai TC-08 beserta dokumentasi foto/screenshot sebelum batas pengumpulan 13 Desember 2026."
    )

    try:
        doc.save(OUT)
        print(f"[OK] Proposal Word dibuat: {OUT}")
    except (PermissionError, OSError):
        doc.save(OUT_FALLBACK)
        print(f"[OK] File utama terkunci. Disimpan ke: {OUT_FALLBACK}")


def render_images():
    chrome = r"C:\Program Files\Google\Chrome\Application\chrome.exe"
    base = "file:///" + os.path.join(DOCS, "desain_3d_interaktif.html").replace("\\", "/").replace(" ", "%20")
    jobs = [
        ("desain_3d_prototipe_tanaman_kecil.png", "?hq=1&view=rangkaian", "1600,1000"),
        ("desain_3d_wiring_breadboard_jumper.png", "?hq=1&view=skema", "1600,1000"),
        ("desain_3d_mode_darurat_prd.png", "?hq=1&view=mode_b", "1600,1000"),
        ("preview_3d_interaktif.png", "?view=rangkaian&still=1&tc=dry&sel=pump", "1280,760"),
    ]
    for name, qs, size in jobs:
        with tempfile.TemporaryDirectory() as prof:
            r = subprocess.run(
                [chrome, "--headless=new", "--disable-gpu", f"--user-data-dir={prof}", f"--window-size={size}",
                 "--virtual-time-budget=3000", f"--screenshot={os.path.join(ASSETS, name)}", base + qs],
                capture_output=True, text=True,
            )
            print("render", name, r.returncode)


if __name__ == "__main__":
    if "--render" in sys.argv:
        render_images()
    build()
