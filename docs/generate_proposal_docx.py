import os
import sys
import shutil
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
    r = hp.add_run("Proposal Prototipe Awal — Smart Mini Greenhouse")
    r.font.size = Pt(8.5)
    r.font.color.rgb = RGBColor(100, 116, 139)
    fp = sec.footer.paragraphs[0]
    fp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    r1 = fp.add_run("Halaman ")
    r1.font.size = Pt(9)
    rn = fp.add_run()
    rn.font.size = Pt(9)
    g.add_page_number_to_run(rn)

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(60)
    rr = p.add_run("PROPOSAL PROTOTIPE AWAL")
    rr.bold = True
    rr.font.size = Pt(20)
    rr.font.color.rgb = RGBColor(20, 83, 45)
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(18)
    rr = p.add_run("SMART MINI GREENHOUSE PADA TANAMAN KECIL\nTrainer Kit ESP32 + Breadboard + Kabel Jumper (Tanpa Servo)")
    rr.bold = True
    rr.font.size = Pt(14)
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(30)
    rr = p.add_run("Disusun oleh: [Isi Nama Kelompok / NIM]\n[Isi Program Studi & Institusi]")
    rr.italic = True
    rr.font.size = Pt(11)
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(40)
    rr = p.add_run("Catatan: gambar 3D adalah ilustrasi konsep; rangkaian belum diuji pada perangkat fisik dan perlu dikalibrasi.")
    rr.italic = True
    rr.font.size = Pt(9.5)
    rr.font.color.rgb = RGBColor(100, 116, 139)
    doc.add_page_break()

    g.add_chapter_heading(doc, "BAB I. KONSEP & TUJUAN")
    g.add_body_p(doc, "Prototipe awal memakai perangkat IoT yang sudah ada (Trainer Kit ESP32 V4), diperluas dengan kabel jumper dan breadboard agar sensor dan aktuator dapat dijangkaukan ke tanaman kecil di atas meja. Servo belum dipasang (ENABLE_SERVO = false); suhu tinggi ditandai LED4 biru (GPIO 27) dan Buzzer/LED1 saat kritis.")
    g.add_body_p(doc, "Firmware dan Web Dashboard yang ada tetap dipakai: mode AUTO/MANUAL, threshold tersimpan NVS, proteksi level air, dan akses dari HP melalui http://192.168.4.1.")

    g.add_chapter_heading(doc, "BAB II. PERANGKAT")
    g.add_styled_table(
        doc,
        ["Kelompok", "Komponen", "Keterangan"],
        [
            ["Sudah ada", "ESP32, OLED, LED1-4, Button1-4, Buzzer, LDR, Relay, DHT11, HC-SR04, potensiometer", "Dipakai apa adanya"],
            ["Dipindah via jumper", "DHT11, HC-SR04", "Cabut dari soket bila memungkinkan; bila tersolder, dekatkan board ke tanaman"],
            ["Tidak dipasang", "Servo SG90 (GPIO 23)", "ENABLE_SERVO = false"],
            ["Tambahan murah", "Breadboard, kabel jumper, pot + tanaman kecil, gelas/botol 15-20 cm", "-"],
            ["Opsional", "Probe soil moisture, pompa celup mini 5V + selang, LED + resistor 220 ohm", "Estimasi ± Rp 35.000-85.000 (indikatif)"],
        ],
        col_widths=[3.0, 8.0, 5.6],
    )

    g.add_chapter_heading(doc, "BAB III. TABEL SAMBUNGAN KABEL JUMPER")
    g.add_styled_table(
        doc,
        ["Fungsi", "Pin ESP32", "Sambungan"],
        [
            ["Suhu & RH (DHT11)", "GPIO 32", "VCC 3.3V, GND, DATA ke GPIO 32"],
            ["Cahaya (LDR)", "GPIO 39", "Tetap di board"],
            ["Kelembapan tanah", "GPIO 34 (atau pot GPIO 35)", "Probe: VCC 3.3V, GND, AOUT ke GPIO 34"],
            ["Level air (HC-SR04)", "Trig 5 / Echo 18", "VCC 5V, GND; di bibir gelas menghadap air"],
            ["Pompa mini 5V", "GPIO 19 (Relay)", "5V ke COM, NO ke pompa (+), pompa (-) ke GND"],
            ["Grow light tambahan", "GPIO 2", "Resistor 220 ohm ke LED (+), LED (-) ke GND"],
            ["Servo", "GPIO 23", "Dikosongkan"],
        ],
        col_widths=[4.2, 4.2, 8.2],
    )
    g.add_bullet_p(doc, "Probe di GPIO 34: ", "ubah PIN_POT_SOIL ke 34 (PIR nonaktif). Probe kapasitif umumnya bernilai tinggi saat kering, set POT_INVERTED true.")
    g.add_bullet_p(doc, "Level air: ", "firmware membaca jarak 3-18 cm; cocok untuk gelas/botol sekitar 15-20 cm.")
    g.add_bullet_p(doc, "Pompa: ", "pompa kecil boleh dari pin 5V; bila board reset, pakai powerbank terpisah dengan GND disatukan.")

    g.add_chapter_heading(doc, "BAB IV. DESAIN 3D")
    g.add_body_p(doc, "Gambar berikut adalah ilustrasi konsep (bukan gambar teknik berskala) dari model interaktif docs/desain_3d_interaktif.html.")
    for path, cap in [
        (IMG_PR, "Gambar 4.1 Meja simulasi: Trainer Kit, breadboard, tanaman kecil, dan gelas air"),
        (IMG_WI, "Gambar 4.2 Rangkaian breadboard dan kabel jumper (tanpa servo)"),
        (os.path.join(ASSETS, "desain_3d_mode_darurat_prd.png"), "Gambar 4.3 Mode B darurat tanpa belanja alat"),
        (IMG_PV, "Gambar 4.4 Tampilan model 3D interaktif"),
    ]:
        if os.path.exists(path):
            g.add_figure(doc, path, 15.2, cap)

    g.add_chapter_heading(doc, "BAB V. SKENARIO UJI")
    g.add_bullet_p(doc, "Cahaya: ", "tutup LDR, cahaya < 35%, LED2 menyala.")
    g.add_bullet_p(doc, "Penyiraman: ", "tanah kering < 40%, relay klik, LED3 hijau, pompa menyiram; tanah basah, pompa mati.")
    g.add_bullet_p(doc, "Proteksi air: ", "level air < 15%, pompa dicegah menyala.")
    g.add_bullet_p(doc, "Suhu tinggi tanpa servo: ", "suhu > 31 C, LED4 biru menyala; suhu >= 33 C atau suhu tinggi + tanah kering, Buzzer + LED1 (KRITIS).")
    g.add_bullet_p(doc, "Pantau dari HP: ", "sambung ke Wi-Fi SmartGreenhouse-ERP32 sandi 12345678, buka http://192.168.4.1.".replace("ERP32", "ESP32"))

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
            r = subprocess.run([chrome, "--headless=new", "--disable-gpu", f"--user-data-dir={prof}", f"--window-size={size}",
                                "--virtual-time-budget=3000", f"--screenshot={os.path.join(ASSETS, name)}", base + qs],
                               capture_output=True, text=True)
            print("render", name, r.returncode)


if __name__ == "__main__":
    if "--render" in sys.argv:
        render_images()
    build()
