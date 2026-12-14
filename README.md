# Don - Key Auto Limit

**Limitador Inteligente de Mastering con Lookahead & True-Peak para macOS (VST3 / AU / Standalone)**  
*Desarrollado bajo la identidad visual minimalista de **Don - Key Audio** — Free & Open Source (GPL-3.0).*

---

## Características / Features

- **Lookahead de 2.5 ms + True-Peak**: Captura picos inter-muestra sin distorsión digital ni recortes abruptos.
- **Auto-Release Inteligente (Doble Etapa)**: Adapta la recuperación automáticamente entre transientes rápidos y material sostenido para máxima transparencia.
- **Character (Saturación Armónica Suave)**: Calidez analógica opcional antes del techo brickwall.
- **Unity A/B Match**: Igualación de ganancia para comparar la dinámica real sin el sesgo de "más fuerte suena mejor".
- **Visualización en Tiempo Real**: Forma de onda de salida (`#38BDF8`) y curva de reducción de ganancia (`#F97316`) sobre fondo Carbón Estudio (`#12141A`).

---

## Compilar e instalar en macOS

```bash
git clone https://github.com/manueljcamargop/Don-Key-Auto-Limit.git
cd Don-Key-Auto-Limit
chmod +x scripts/build_macos.sh
./scripts/build_macos.sh --install
```

*(También puedes descargar el paquete Universal `arm64 + x86_64` compilado desde **GitHub Actions**).*
