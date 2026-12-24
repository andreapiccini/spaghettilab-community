from pathlib import Path
Path("large.sbs").write_text(".chapter main protothread autostart\n" + "NOP\n" * 60000 + "PUSH_I32 4660\nSTORE_L 0\nHALT\n")
