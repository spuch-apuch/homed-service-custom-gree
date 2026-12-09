![HOMEd Custom Gree](.github/logo.png)

# HOMEd Custom Gree

Сервис для управления кондиционерами Gree (и совместимыми брендами) по локальной сети без облака. Протокол Gree UDP (порт 7000), поддерживаются оба варианта шифрования: AES-128-ECB (V1) и AES-128-GCM (V2), версия определяется автоматически при привязке (bind).

Для компиляции необходим базовый проект:\
https://github.com/u236/homed-service-common

## Сборка

### Требования

- Qt 5.15 с модулем QtMqtt. Готовые сборки Qt 5 и кросс-компиляторы GCC под разные платформы можно скачать с вики HOMEd: https://wiki.homed.dev/common/build/
- Рядом с репозиторием должен лежать клон базового проекта `homed-common` (https://github.com/u236/homed-service-common), `.pro`-файл подключает его как `../homed-common`:

```bash
# если клонирован под именем homed-service-common — достаточно симлинка
ln -s homed-service-common ../homed-common
```

### Кросс-сборка в Docker

Пример для aarch64 (Xiaomi AX3000T) и arm cortex-a7 (Xiaomi DGNWG05LM, Geniatech GTW360). Имена каталогов `gcc-*`/`qt-*` зависят от скачанных архивов с вики; здесь они лежат в `~/.cache/homed-toolchain`:

```bash
# aarch64 (образ ubuntu:24.04, нужен только make)
docker run --rm \
  -v ~/.cache/homed-toolchain:/tc \
  -v ~/hobby:/src \
  ubuntu:24.04 bash -c '
    apt-get update && apt-get install -y make &&
    export PATH=/tc/gcc-aarch64-openwrt-musl/bin:$PATH &&
    mkdir -p /src/homed-service-custom-gree/build-openwrt-aarch64 &&
    cd /src/homed-service-custom-gree/build-openwrt-aarch64 &&
    /tc/qt-aarch64-openwrt-musl/bin/qmake ../homed-custom-gree.pro &&
    make -j$(nproc)'

# arm cortex-a7 (образ debian:bullseye-slim, нужны g++ и make)
docker run --rm \
  -v ~/.cache/homed-toolchain:/tc \
  -v ~/hobby:/src \
  debian:bullseye-slim bash -c '
    apt-get update && apt-get install -y g++ make &&
    export PATH=/tc/gcc-arm-openwrt-musl/bin:$PATH &&
    mkdir -p /src/homed-service-custom-gree/build-openwrt-a7 &&
    cd /src/homed-service-custom-gree/build-openwrt-a7 &&
    /tc/qt-arm-openwrt-musl/bin/qmake ../homed-custom-gree.pro &&
    make -j$(nproc)'
```

Готовый бинарник `homed-custom-gree` появится в соответствующем каталоге `build-*`.

## Конфигурация

Файл `/etc/homed/homed-custom-gree.conf`, каждое устройство — отдельная секция:

```ini
[aeronik]
address = 192.168.3.158
;key =                ; опционально: ключ шифрования, чтобы пропустить bind (только для V1)
debug = false
```

## Возможности

- термостат: режим (off/auto/cool/dry/fan/heat), целевая и текущая температура
- скорость вентилятора, вертикальный/горизонтальный свинг
- переключатели: turbo, quiet, подсветка, сон, ионизатор, xfan, энергосбережение, steady heat (8 °C), fresh air
- сенсоры (если поддерживаются устройством): уличная температура, влажность, температура теплообменников (внутреннего/наружного), температура и частота компрессора, код ошибки
