# Sexynos-WOA

[English](README.md) · **Русский**

Windows 11 ARM64 на Samsung Galaxy S8 (Exynos 8895, `dreamlte`).

![Galaxy S8 с меню Sexynos-WOA и рабочим столом Windows 11](Docs/banner.png)

*Слева превью UEFI. Справа скриншот Windows с телефона.* [Векторный баннер](Docs/banner.svg)

[Установка Windows](Docs/INSTALL.ru.md) · [Сборка UEFI и драйверов](Docs/BUILD.ru.md) · [Инструкция для агента](AGENTS.ru.md)

## Проверенная конфигурация

| Компонент | Версия или конфигурация |
| --- | --- |
| Устройство | Galaxy S8 на Exynos (`dreamlte`). В записях проекта фигурируют SM-G950F и SM-G950N. |
| Windows | Windows 11 **Pro ARM64 22H2**, сборка ОС **22621.1265** |
| Прошивка | Samsung S-Boot → Sexynos-WOA на EDK II в разделе `BOOT` |
| Загрузчики Windows | ARM64 `bootmgfw.efi` на ESP → `winload.efi` → Windows на UFS. В архиве расширенного ESP `bootmgfw.efi` **22621.5337**, у подготовленного пропатченного `winload.efi` PE-ресурс версии **22621.1194**. Встроенный резервный `BOOTAA64.EFI` — **22621.1**. |
| Recovery | TWRP в разделе `RECOVERY`, доступен из меню UEFI |

## Что работает

| Компонент | Статус | Подробности |
| --- | --- | --- |
| Меню UEFI и загрузка с UFS | Работает | Запуск Windows, настройки UEFI и перезагрузка в TWRP. |
| USB Host | Работает | Штатный драйвер xHCI Windows. |
| Тачскрин | Работает | До 10 одновременных касаний. |
| Wi-Fi | Работает | BCM4361 сканирует 2,4/5 ГГц и подключается по WPA2. |
| Вывод Mali-G71 и D3D11 | **Нестабильно** | Аппаратный рендер работает. Композиция рабочего стола может вызвать чёрный экран, тайм-аут GPU и BSOD. Стабильные 60 FPS не подтверждены. |
| Аппаратные кнопки | Работают | Громкость, Power и Bixby. |
| Батарея и RGB LED | Работают | Уровень заряда, состояние зарядки и индикатор уведомлений. |
| Modern Standby | Частично | Windows сообщает о поддержке S0 Low Power Idle. Расход батареи и надёжность выхода из сна не проверены. |
| Встроенный звук и Bluetooth | Недоступны | Оба драйвера исключены из установки. |

**Перед тестом Mali отключите размытие.** Откройте **Параметры → Специальные возможности → Визуальные эффекты → Эффекты прозрачности** и выключите переключатель. Это убирает один из сценариев, вызывающих сбой GPU. BSOD всё ещё возможен. [Справка Microsoft](https://support.microsoft.com/en-us/accessibility/windows/magnifier/appendix-d-set-up-your-device-for-screen-comfort)

Windows и ключи подписи в Git не входят. См. [версии драйверов](driver_status.ru.md) и [гайд по установке](Docs/INSTALL.ru.md).

[USB Host](Docs/Usb.ru.md) · [Кадровый буфер](Docs/Framebuffer.ru.md)
