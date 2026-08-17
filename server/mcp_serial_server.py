import time
import json
import serial
import serial.tools.list_ports
from fastmcp import FastMCP

# Initialize FastMCP Server
mcp = FastMCP("ESP32-CYD WiFi Sniffer Control")

# Global serial connection state
_serial_conn = None
_current_port = None
BAUD_RATE = 115200

def get_serial(port: str):
    """Gets or initializes the global serial connection, preventing resets on reuse."""
    global _serial_conn, _current_port
    
    # If the port has changed, close the old connection first
    if _serial_conn and _current_port != port:
        try:
            _serial_conn.close()
        except Exception:
            pass
        _serial_conn = None
        
    _current_port = port
    
    # If connection is alive, return it
    if _serial_conn and _serial_conn.is_open:
        return _serial_conn
        
    # Open new serial connection
    try:
        ser = serial.Serial()
        ser.port = port
        ser.baudrate = BAUD_RATE
        ser.timeout = 1  # 1 second read timeout
        ser.dsrdtr = False
        ser.rtscts = False
        
        # Open port
        ser.open()
        
        # Try to prevent DTR/RTS reset toggle
        ser.dtr = False
        ser.rts = False
        
        # Wait a short duration for the ESP32 to boot if a reset occurred
        time.sleep(2.0)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        _serial_conn = ser
        return _serial_conn
    except Exception as e:
        raise RuntimeError(f"Port {port} acilamadi: {e}")

@mcp.tool()
def list_ports() -> str:
    """Bilgisayardaki aktif seri portları (COM portları) listeler."""
    ports = serial.tools.list_ports.comports()
    if not ports:
        return "Aktif seri port bulunamadi. Cihazinizin bagli oldugundan emin olun."
    
    result = []
    for port, desc, hwid in sorted(ports):
        result.append(f"- {port}: {desc} [{hwid}]")
    return "\n".join(result)

@mcp.tool()
def scan_wifi(port: str = "COM3") -> str:
    """ESP32 CYD cihazini kullanarak ortamdaki Wi-Fi aglarini tarar.
    
    Args:
        port: ESP32'nin bagli oldugu COM portu (Orn: 'COM3').
    """
    try:
        ser = get_serial(port)
        ser.reset_input_buffer()
        
        # Tarama komutunu gonder
        cmd = {"cmd": "scan"}
        ser.write((json.dumps(cmd) + "\n").encode("utf-8"))
        
        # Wi-Fi taramasi 3-8 saniye surebilir, bu yuzden uzun sure bekliyoruz
        start_time = time.time()
        timeout = 15.0
        
        while time.time() - start_time < timeout:
            if ser.in_waiting:
                line = ser.readline().decode("utf-8", errors="ignore").strip()
                if not line:
                    continue
                try:
                    data = json.loads(line)
                    if data.get("status") == "scan_results":
                        # Basarili tarama sonucu
                        networks = data.get("networks", [])
                        return json.dumps(networks, indent=2)
                except json.JSONDecodeError:
                    # JSON disindaki loglari yok say
                    continue
            time.sleep(0.1)
            
        return "Hata: Tarama sonucu zaman asimina ugradi."
    except Exception as e:
        global _serial_conn
        if _serial_conn:
            try:
                _serial_conn.close()
            except Exception:
                pass
            _serial_conn = None
        return f"Hata: {e}"

@mcp.tool()
def send_alert(message: str, threat_level: str = "red", title: str = "GUVENLIK UYARISI", port: str = "COM3") -> str:
    """ESP32 CYD ekranina bir uyarı mesajı gonderir ve RGB LED'i kontrol eder.
    
    Args:
        message: Ekranda gosterilecek uyari mesaji (Maksimum 80 karakter).
        threat_level: Tehdit seviyesi. 'red' (Kirmizi - Kritik), 'yellow' (Sari - Supheli), 'green' (Yesil - Guvenli) veya 'blue' (Mavi - Bilgi).
        title: Uyari basligi (Orn: 'ROGUE AP DETECTED').
        port: ESP32'nin bagli oldugu COM portu (Orn: 'COM3').
    """
    try:
        ser = get_serial(port)
        ser.reset_input_buffer()
        
        cmd = {
            "cmd": "alert",
            "title": title,
            "text": message,
            "level": threat_level
        }
        
        ser.write((json.dumps(cmd) + "\n").encode("utf-8"))
        
        # Yanit bekle
        start_time = time.time()
        timeout = 3.0
        
        while time.time() - start_time < timeout:
            if ser.in_waiting:
                line = ser.readline().decode("utf-8", errors="ignore").strip()
                if not line:
                    continue
                try:
                    data = json.loads(line)
                    if data.get("status") == "alert_shown":
                        return f"Basarili: Uyari gonderildi. Seviye: {threat_level}"
                except json.JSONDecodeError:
                    continue
            time.sleep(0.1)
            
        return "Uyari gonderildi ancak cihazdan teyit alinamadi."
    except Exception as e:
        global _serial_conn
        if _serial_conn:
            try:
                _serial_conn.close()
            except Exception:
                pass
            _serial_conn = None
        return f"Hata: {e}"

if __name__ == "__main__":
    import sys
    print("ESP32-CYD WiFi Sniffer MCP Sunucusu baslatiliyor...", file=sys.stderr)
    mcp.run()
