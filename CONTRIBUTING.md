# Contributing

1. Copy `firmware/config.h.example` to `firmware/src/config.h` and `dashboard/.env.example` to `dashboard/.env` for local development.
2. **Never commit** `firmware/src/config.h`, `dashboard/.env`, or any Firebase service-account JSON files.
3. Before opening a pull request, verify all automated checks pass:
   - `pio test -d firmware -e native`
   - `pio run -d firmware -e esp32dev`
   - `npm --prefix dashboard run lint`
   - `npm --prefix dashboard test -- --run`
   - `npm --prefix dashboard run build`
