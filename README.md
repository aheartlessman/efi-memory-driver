# EFI Memory Driver

UEFI Runtime DXE-драйвер для чтения и записи физической памяти через перехват EFI Runtime Services.

## Как это работает

```
 Windows Usermode App (efi-client)
         |
         |  SetFirmwareEnvironmentVariable("StealthCmd", ...)
         |  GetFirmwareEnvironmentVariable("StealthResult", ...)
         v
 Windows Kernel  -->  EFI Runtime Services
         |
         v
 EfiMemoryDriver (этот проект)
   HookedSetVariable()  -->  ProcessCommand()
   HookedGetVariable()  -->  Return mResultBuffer
         |
         v
   ReadPhysical() / WritePhysical()
```

Драйвер перехватывает `SetVariable` и `GetVariable` в таблице EFI Runtime Services. Когда клиент вызывает `SetFirmwareEnvironmentVariable` с именем `"StealthCmd"`, драйвер обрабатывает команду (чтение/запись памяти) и сохраняет результат. Клиент затем читает результат через `GetFirmwareEnvironmentVariable` с именем `"StealthResult"`.

## Связанные репозитории

| Репозиторий | Описание |
|---|---|
| [**efi-memory-driver**](https://github.com/aheartlessman/efi-memory-driver) | UEFI драйвер (этот репо) |
| [**efi-loader**](https://github.com/aheartlessman/efi-loader) | UEFI загрузчик, устанавливает драйвер при старте |
| [**efi-client**](https://github.com/aheartlessman/efi-client) | Windows клиент для взаимодействия с драйвером |

## Требования

- **Secure Boot** отключен в BIOS
- **EDK2** для сборки
- **Visual Studio 2019/2022** с C++ Build Tools
- **NASM** (для EDK2)
- **Python 3.x** (для EDK2 build system)

## Структура

```
EfiMemoryDriver/
├── Main.c                 # Точка входа, хуки SetVariable/GetVariable
├── MemoryOps.c            # Реализация чтения/записи физической памяти
├── MemoryOps.h            # Заголовки операций с памятью
├── SharedMemory.h         # Общие структуры данных (идентичны с efi-client)
├── EfiMemoryDriver.inf    # EDK2 module definition
├── EfiMemoryDriver.dsc    # EDK2 platform description (собирает драйвер + загрузчик)
├── EfiMemoryDriver.dec    # EDK2 package declaration
├── build_efi.bat          # Скрипт сборки
├── install_efi.bat        # Скрипт установки (требует Admin)
└── uninstall_efi.bat      # Скрипт удаления (требует Admin)
```

## Сборка

### 1. Подготовка EDK2

```bash
git clone https://github.com/tianocore/edk2.git
cd edk2
git submodule update --init
```

### 2. Размещение проектов в EDK2

```bash
# Клонировать этот репозиторий и efi-loader внутрь edk2/
cd edk2
git clone https://github.com/aheartlessman/efi-memory-driver.git EfiMemoryDriver
git clone https://github.com/aheartlessman/efi-loader.git Loader
```

### 3. Сборка

```bash
cd edk2
edksetup.bat
cd EfiMemoryDriver
build_efi.bat
```

Результат: `Build/EfiMemoryDriver/RELEASE_VS2019/X64/EfiMemoryDriver.efi` и `Loader.efi`

## Установка

> **ВАЖНО**: Подготовьте Windows Recovery USB перед установкой!

1. Отключите Secure Boot в BIOS
2. Скопируйте `Loader.efi`, `EfiMemoryDriver.efi` и чистый `bootmgfw.efi` в папку с `install_efi.bat`
3. Запустите `install_efi.bat` от имени администратора
4. Перезагрузите систему

Скрипт:
- Сохранит оригинальный `bootmgfw.efi` как `bootmgfw_orig.efi`
- Установит `Loader.efi` как `bootmgfw.efi`
- Скопирует `EfiMemoryDriver.efi` на EFI раздел

## Удаление

```bash
# От имени администратора
uninstall_efi.bat
```

Или вручную через Windows Recovery:
```bash
mountvol S: /s
copy S:\EFI\Microsoft\Boot\bootmgfw_orig.efi S:\EFI\Microsoft\Boot\bootmgfw.efi
```

## Поддерживаемые команды

| Команда | PID | Описание | Статус |
|---|---|---|---|
| `READ_PROCESS_MEMORY` | 0 | Чтение физической памяти | Работает |
| `WRITE_PROCESS_MEMORY` | 0 | Запись в физическую память | Работает |
| `READ_PROCESS_MEMORY` | >0 | Чтение памяти процесса (через CR3) | TODO |
| `WRITE_PROCESS_MEMORY` | >0 | Запись в память процесса (через CR3) | TODO |
| `GET_MOD_INFO` | any | Получение базового адреса модуля | TODO |

## Ограничения

- Максимальный размер одной операции: 1024 байт
- PID != 0 пока не поддерживается (требуется CR3 lookup)
- Требуется отключенный Secure Boot
- Клиент должен запускаться с правами администратора
