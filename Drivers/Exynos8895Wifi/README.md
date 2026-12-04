# BCM4361 Wi-Fi

Драйвер WiFiCx и NetAdapterCx для Galaxy S8 (`dreamlte`) и Windows 11 ARM64 22621. Устройство объявляется в UEFI как `ACPI\EXYN8897`. Проверены сканирование 2,4/5 ГГц и подключение по WPA2. Ключи WPA2 и DHCP обслуживает Windows, управление кольцами прошивки BCM4361 выполняет драйвер.

Для сборки передайте в `python3 Tools/build_wifi_driver.py /путь/к/firmware` каталог с локальным `s8_wlan_fw.h`, содержащим прошивку BCM4361, NVRAM платы и CLM. Нужны Windows SDK/WDK, WiFiCx 1.0, NetAdapterCx 2.2 и KMDF 1.33. После изменения INF или SYS соберите каталог Windows MakeCat заново. Для подписи каталогов из журнала Windows используется `python3 Tools/build_wifi_driver.py --catalog-log LOG` со строкой `WIFI_CATALOG_BASE64`.

Код WiFiCx основан на Exynos9820WlanCx из проекта ilyatbn/exynos-woa (`b5696c1`). Условия лицензии указаны в [LICENSE.WiFiCx](LICENSE.WiFiCx). Транспорт BCM4361 перенесён из GPL-2.0-only исходников UEFI-8895.
