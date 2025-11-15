#include <coreinit/memheap.h>
#include <coreinit/filesystem_fsa.h>
#include <coreinit/debug.h>
#include <coreinit/memory.h>
#include <coreinit/memorymap.h>
#include <coreinit/mcp.h>

#include <procui.h>

#include <nn/act.h>
#include <nn/ac.h>
#include <nn/ndm.h>

#include <avm/tv.h>
#include <avm/drc.h>

#include <scffnd_ScalableFontEngine.h>

#include <sciEnum.h>
#include <sciPublicApi.h>

#include <string>

#include <screen.cpp>

#define NUM_SCREENS 2
#define SCREEN_HEAP_SIZE 0x200000

#define MAX_ERROR_MESSAGE_LINES 9
#define MAX_ERROR_LINE_LENGTH 1024

// Not entirely sure if these messages should be in a separate file
static const char* errorMessageJapanese[] = {
  "エラーコード",
  "エラーが発生しました｡\n\n本体の電源ボタンを4秒以上押して\n電源をOFFにしてください｡",
  "本体保存メモリーまたは\nUSB記録メディアに異常があります｡\n\nWii U取扱説明書(冊子)をご覧になり､\n任天堂サービスセンターに\nエラーコードをお伝えください｡",
  "本体保存メモリーに異常があります｡\n\nWii U取扱説明書(冊子)をご覧になり､\n任天堂サービスセンターに\nエラーコードをお伝えください｡",
  "本体保存メモリーに異常があります｡\n\nWii U取扱説明書(冊子)をご覧になり､\n任天堂サービスセンターに\nエラーコードをお伝えください｡",
  "USB記録メディアに異常があります｡\n\nお使いのUSB記録メディアの\n取扱説明書をご覧になり､\nメーカーにお問い合わせください｡",
  "USB記録メディアが取り外されました｡\n本体の電源ボタンを4秒以上押して電源をOFFにし､\nUSB記録メディアを接続し直してください｡\n\n以上の操作で解決しない場合は、USB記録メディアに\n十分な電力が供給されていない可能性があります｡\nお使いのUSB記録メディアに合わせて\nACアダプターまたはY字USBケーブルをご利用ください｡",
  "ディスクが取り出されました｡\n\n本体の電源ボタンを4秒以上押して\n電源をOFFにしてください｡",
  "ディスクを読み取れませんでした｡\nディスクドライブ、またはディスクに\n異常がある可能性があります｡\n\nWii U取扱説明書(冊子)をご覧になり､\n任天堂サービスセンターに\nエラーコードをお伝えください｡",
  "データを保存できませんでした｡\nUSB記録メディアが\n書き込み禁止になっています｡\n\nお使いのUSB記録メディアの\n取扱説明書をご覧になり､\n書き込み禁止状態を解除してください｡",
  "データを保存できませんでした｡\nUSB記録メディアが\n書き込み禁止になっています｡\n\nお使いのUSB記録メディアの\n取扱説明書をご覧になり､\n書き込み禁止状態を解除してください｡"
};

static const char* errorMessageEUEnglish[] = {
  "Error Code",
  "An error has occurred.\n\nPress and hold the POWER Button for\nat least four seconds to turn the console off.",
  "There is a problem with the system memory\nor USB storage device.\n\nPlease contact your local customer support centre,\nquoting the error code. For contact details, check the Wii U\nImportant Information booklet or visit support.nintendo.com.",
  "There is a problem with the system memory.\n\nPlease contact your local customer support centre,\nquoting the error code. For contact details, check the Wii U\nImportant Information booklet or visit support.nintendo.com.",
  "There is a problem with the system memory.\n\nPlease contact your local customer support centre,\nquoting the error code. For contact details, check the Wii U\nImportant Information booklet or visit support.nintendo.com.",
  "There is a problem with the USB storage device.\n\nPlease contact the manufacturer of the device.\nCheck the device's documentation for contact details.",
  "The USB storage device has been disconnected.\nPress and hold the POWER Button for at least four\nseconds to turn the console off, then make sure the device\nis connected properly.\n\nIf the problem persists, the USB storage device may not\nbe receiving enough power. Please use an AC adapter\nor USB Y cable, as applicable.",
  "The disc has been removed.\n\nPress and hold the POWER Button for\nat least four seconds to turn the console off.",
  "The disc could not be read.\nThere may be a problem with the disc drive\nor the disc itself.\n\nPlease contact your local customer support centre,\nquoting the error code. For contact details, check the\nWii U Important Information booklet or visit\nsupport.nintendo.com.",
  "Data could not be saved.\nThe USB storage device\nis write-protected.\n\nPlease refer to the manual for the\ndevice and disable write-protection.",
  "There is a problem with the disc drive.\n\nPlease contact your local customer support centre,\nquoting the error code. For contact details, check the\nWii U Important Information booklet or visit\nsupport.nintendo.com."
};

static const char* errorMessageUSEnglish[] = {
  "Error Code",
  "An error has occurred.\n\nPlease press and hold the POWER Button for\nat least four seconds to turn the console off.",
  "There is a problem with the system memory or\nUSB storage device.\n\nFor help, make a note of the error code and visit\nsupport.nintendo.com.",
  "There is a problem with the system memory.\n\nFor help, make a note of the error code and visit\nsupport.nintendo.com.",
  "There is a problem with the system memory.\n\nFor help, make a note of the error code and visit\nsupport.nintendo.com.",
  "There is a problem with the USB storage device.\n\nPlease contact the manufacturer of the device.\nCheck the device's manual for contact information.",
  "The USB storage device has been removed. Please press and\nhold the POWER Button for at least four seconds to turn the\nconsole off, and then reconnect the USB storage device.\n\nIf the problem persists, the USB storage device may not\nbe receiving enough power. Turn the console off, and either\nconnect an AC adapter to the USB storage device, or connect\nthe device to the console using a USB Y cable, as applicable.",
  "The disc has been removed.\n\nPlease press and hold the POWER Button for\nat least four seconds to turn the console off.",
  "An error occurred while reading the disc. \n\nFor help, make a note of the error code\nand visit support.nintendo.com.",
  "Data could not be saved.\nThe USB storage device\nis write-protected.\n\nPlease refer to the manual for the\ndevice and disable write-protection.",
  "There is a problem with the disc drive.\n\nFor help, make a note of the error code\nand visit support.nintendo.com."
};

static const char* errorMessageUSFrench[] = {
  "Code d'erreur ",
  "Une erreur est survenue.\n\nMaintenez le bouton POWER\nde la console pendant plus de\nquatre secondes pour l'éteindre.",
  "Il y a un problème avec la mémoire de la console\nou avec le support de sauvegarde USB.\n\nSi le problème persiste, veuillez prendre note\ndu code d'erreur et visitez le site support.nintendo.com.",
  "Il y a un problème avec la mémoire de la console.\n\nSi le problème persiste, veuillez prendre note\ndu code d'erreur et visitez le site support.nintendo.com.",
  "Il y a un problème avec la mémoire de la console.\n\nSi le problème persiste, veuillez prendre note\ndu code d'erreur et visitez le site support.nintendo.com.",
  "Il y a un problème avec le support de sauvegarde USB.\n\nContactez le fabricant de l'appareil, dont vous trouverez\nles coordonnées dans la documentation correspondante.",
  "Le support de sauvegarde USB a été débranché. Maintenez\nle bouton POWER enfoncé pendant plus de quatre secondes\npour éteindre la console, et vérifiez que le support USB est\nbranché correctement.\nSi le problème persiste, il se peut que le support de\nsauvegarde USB ne soit pas suffisamment alimenté. Selon le\ntype de support utilisé, branchez-le à un bloc d'alimentation,\nou branchez-le à la console Wii U via un câble USB en Y.",
  "Le disque a été retiré.\n\nMaintenez le bouton POWER\nde la console pendant plus de\nquatre secondes pour l'éteindre.",
  "Une erreur est survenue pendant la lecture du disque.\n\nVeuillez prendre note du code d'erreur\net visitez le site support.nintendo.com.",
  "La sauvegarde des données a échoué.\nLe support de sauvegarde USB\nest protégé en écriture.\n\nDésactivez la protection du\nsupport de sauvegarde USB.\nPour plus d'informations,\nconsultez son mode d'emploi.",
  "Un problème survenu avec le lecteur.\n\nSi le problème persiste, veuillez prendre\nnote du code d'erreur et visitez le site\nsupport.nintendo.com."
};

static const char* errorMessageEUFrench[] = {
  "Code d'erreur",
  "Une erreur est survenue.\n\nMaintenez le bouton POWER\nde la console pendant plus de\nquatre secondes pour l'éteindre.",
  "Il y a un problème avec le support de sauvegarde USB\nou avec la mémoire de la console.\n\nCommuniquez le code d'erreur au service\nconsommateurs Nintendo, dont vous trouverez\nles coordonnées dans le livret d'informations\nimportantes et sur le site support.nintendo.com.",
  "Il y a un problème avec la mémoire de la console.\n\nCommuniquez le code d'erreur au service\nconsommateurs Nintendo, dont vous trouverez\nles coordonnées dans le livret d'informations\nimportantes et sur le site support.nintendo.com.",
  "Il y a un problème avec la mémoire de la console.\n\nCommuniquez le code d'erreur au service\nconsommateurs Nintendo, dont vous trouverez\nles coordonnées dans le livret d'informations\nimportantes et sur le site support.nintendo.com.",
  "Il y a un problème avec le support de sauvegarde USB.\n\nContactez le fabricant de l'appareil, dont vous trouverez les\ncoordonnées dans la documentation correspondante.",
  "Le support de sauvegarde USB a été déconnecté. Maintenez\nle bouton POWER enfoncé pendant plus de quatre secondes\npour éteindre la console, et vérifiez que le support USB est\nconnecté correctement.\nSi le problème persiste, il se peut que le support de\nsauvegarde USB ne soit pas suffisamment alimenté. Selon le\ntype de support utilisé, branchez-le à un bloc d'alimentation,\nou connectez-le à la console Wii U via un câble USB en Y.",
  "Le disque a été retiré.\n\nMaintenez le bouton POWER\nde la console pendant plus de\nquatre secondes pour l'éteindre.",
  "La lecture du disque a échoué.\nIl se peut qu'un problème soit survenu avec\nle lecteur ou avec le disque.\n\nCommuniquez le code d'erreur au service\nconsommateurs Nintendo, dont vous trouverez\nles coordonnées dans le livret d'informations\nimportantes et sur le site support.nintendo.com.",
  "La sauvegarde des données a échoué.\nLe support de sauvegarde USB\nest protégé en écriture.\n\nDésactivez la protection du\nsupport de sauvegarde USB.\nPour plus d'informations,\nconsultez son mode d'emploi.",
  "Un problème est survenu avec le lecteur.\n\nCommuniquez le code d'erreur au service\nconsommateurs Nintendo, dont vous trouverez\nles coordonnées dans le livret d'informations\nimportantes et sur le site support.nintendo.com."
};

static const char* errorMessageGerman[] = {
  "Fehler-Code",
  "Ein Fehler ist aufgetreten.\n\nBitte schalte die Konsole aus, indem\ndu den POWER-Schalter mindestens\nvier Sekunden lang gedrückt hältst.",
  "Im Zusammenhang mit dem Speicher der Wii U-Konsole oder\ndem USB-Speichergerät ist ein Fehler aufgetreten.\n\nUm weitere Informationen zu erhalten, wende dich an die\nentsprechende Konsumentenberatung. Halte bitte den\nFehler-Code bereit. Die Kontaktdaten findest du in der\nWii U-Broschüre „Wichtige Informationen“ oder unter\nsupport.nintendo.com.",
  "Im Zusammenhang mit dem Speicher der Wii U-Konsole ist\nein Fehler aufgetreten.\n\nUm weitere Informationen zu erhalten, wende dich an die\nentsprechende Konsumentenberatung. Halte bitte den\nFehler-Code bereit. Die Kontaktdaten findest du in der\nWii U-Broschüre „Wichtige Informationen“ oder unter\nsupport.nintendo.com.",
  "Im Zusammenhang mit dem Speicher der Wii U-Konsole ist\nein Fehler aufgetreten.\n\nUm weitere Informationen zu erhalten, wende dich an die\nentsprechende Konsumentenberatung. Halte bitte den\nFehler-Code bereit. Die Kontaktdaten findest du in der\nWii U-Broschüre „Wichtige Informationen“ oder unter\nsupport.nintendo.com.",
  "Im Zusammenhang mit dem USB-Speichergerät\nist ein Fehler aufgetreten.\n\nBitte wende dich an den Hersteller des USB-\nSpeichergeräts. Lies bitte die Bedienungsanleitung\ndes Geräts, um die Kontaktdaten herauszufinden.",
  "Das USB-Speichergerät wurde entfernt.\nBitte schalte die Konsole aus, indem du den POWER-Schalter\nmindestens vier Sekunden lang gedrückt hältst, und stelle\nsicher, dass das Gerät korrekt angeschlossen ist.\n\nWenn das Problem bestehen bleibt, empfängt das USB-\nSpeichergerät möglicherweise nicht genügend Strom. Verwen-\nde je nach USB-Speichergerät ein Netzteil oder USB-Y-Kabel.",
  "Die Disc wurde entfernt.\n\nBitte schalte die Konsole aus, indem\ndu den POWER-Schalter mindestens\nvier Sekunden lang gedrückt hältst.",
  "Die Disc konnte nicht gelesen werden.\nMöglicherweise ist im Zusammenhang mit dem\nDisc-Laufwerk oder der Disc ein Problem aufgetreten.\n\nBitte wende dich an die entsprechende Konsumentenberatung.\nHalte bitte den Fehler-Code bereit. Die Kontaktdaten findest\ndu in der Wii U-Broschüre „Wichtige Informationen“ oder unter\nsupport.nintendo.com.",
  "Die Daten konnten nicht\ngespeichert werden.\nDas USB-Speichergerät ist\nschreibgeschützt.\n\nBitte lies die Bedienungsanleitung\ndes USB-Speichergeräts und hebe\nden Schreibschutz auf.",
  "Es ist ein Problem im Zusammenhang mit dem Disc-Laufwerk\naufgetreten.\n\nBitte wende dich an die entsprechende Konsumentenberatung.\nHalte bitte den Fehler-Code bereit. Die Kontaktdaten findest\ndu in der Wii U-Broschüre „Wichtige Informationen“ oder unter\nsupport.nintendo.com."
};

static const char* errorMessageItalian[] = {
  "Codice di errore",
  "Si è verificato un errore.\n\nSpegni la console tenendo premuto\nil pulsante POWER per almeno quattro secondi.",
  "Si è verificato un problema con la memoria della console\no con il dispositivo di archiviazione USB.\n\nSe il problema persiste, contatta il servizio clienti\ne comunica il codice di errore. Puoi trovare l'indirizzo\ne il numero di telefono nel libretto Informazioni importanti\ndella console Wii U o nel sito Internet support.nintendo.com",
  "Si è verificato un problema con la memoria della console.\n\nSe il problema persiste, contatta il servizio clienti\ne comunica il codice di errore. Puoi trovare l'indirizzo\ne il numero di telefono nel libretto Informazioni importanti\ndella console Wii U o nel sito Internet support.nintendo.com",
  "Si è verificato un problema con la memoria della console.\n\nSe il problema persiste, contatta il servizio clienti\ne comunica il codice di errore. Puoi trovare l'indirizzo\ne il numero di telefono nel libretto Informazioni importanti\ndella console Wii U o nel sito Internet support.nintendo.com",
  "Si è verificato un problema con il dispositivo\ndi archiviazione USB.\n\nContatta il produttore del dispositivo.\nPer ottenere l'indirizzo e il numero di telefono,\nconsulta il manuale di istruzioni del dispositivo.",
  "Il dispositivo di archiviazione USB è stato scollegato.\nSpegni la console tenendo premuto il pulsante POWER per\nalmeno quattro secondi e assicurati che il dispositivo sia\ncollegato correttamente.\n\nSe il problema persiste, il dispositivo potrebbe non ricevere\nsufficiente energia. Usa un blocco alimentatore o un cavo USB\na Y (se disponibili).",
  "Il disco è stato estratto.\n\nSpegni la console tenendo premuto\nil pulsante POWER per almeno quattro secondi.",
  "Impossibile leggere il disco.\nPotrebbe essersi verificato un problema con\nil lettore del disco o con il disco stesso.\n\nSe il problema persiste, contatta il servizio clienti e comunica\nil codice di errore. Puoi trovare l'indirizzo e il numero di\ntelefono nel libretto Informazioni importanti della console\nWii U o nel sito Internet support.nintendo.com",
  "Impossibile salvare i dati.\nIl dispositivo di archiviazione USB\nè protetto da scrittura.\n\nConsulta il manuale di istruzioni\ndel dispositivo e disattiva la protezione.",
  "Si è verificato un problema con il lettore del disco.\n\nSe il problema persiste, contatta il servizio clienti e comunica\nil codice di errore. Puoi trovare l'indirizzo e il numero di\ntelefono nel libretto Informazioni importanti della console\nWii U o nel sito Internet support.nintendo.com",
};

static const char* errorMessageUSSpanish[] = {
  "Código de error",
  "Se ha producido un error.\n\nMantén oprimido el botén Power\ndurante al menos cuatro segundos\npara apagar la consola.",
  "Hay un problema con la memoria de la consola\no el dispositivo USB de almacenamiento.\n\nPara obtener ayuda, anota el código de error\ny visita support.nintendo.com.",
  "Hay un problema con la memoria de la consola.\n\nPara obtener ayuda, anota el código de error\ny visita support.nintendo.com.",
  "Hay un problema con la memoria de la consola.\n\nPara obtener ayuda, anota el código de error\ny visita support.nintendo.com.",
  "Hay un problema con el dispositivo USB de almacenamiento.\n\nPonte en contacto con el fabricante del dispositivo.\nPara obtener información de contacto, consulta\nla documentación del dispositivo.",
  "El dispositivo USB de almacenamiento se ha desconectado.\nMantén oprimido el botón Power durante al menos cuatro\nsegundos para apagar la consola y, a continuación,\ncomprueba que el dispositivo esté conectado correctamente.\nSi el problema no se soluciona, es posible que el dispositivo\nUSB no esté recibiendo suficiente energía. Conecta un\nadaptador de corriente al dispositivo USB, o bien conecta\ndicho dispositivo a la consola Wii U mediante un cable USB Y.",
  "Se ha extraído el disco.\n\nMantén oprimido el botón Power\ndurante al menos cuatro segundos\npara apagar la consola.",
  "Se ha producido un error durante la lectura del disco.\n\nPara obtener ayuda, anota el código de error\ny visita support.nintendo.com.",
  "No se han podido guardar los datos.\nEl dispositivo USB de almacenamiento\nestá protegido contra escritura.\n\nConsulta la documentación\ndel dispositivo y desprotégelo.",
  "Hay un problema con el lector de discos.\n\nPara obtener ayuda, anota el código de error\ny visita support.nintendo.com.",
};

static const char* errorMessageEUSpanish[] = {
  "Código de error",
  "Se ha producido un error.\n\nMantén pulsado el botón Power\ndurante al menos cuatro segundos\npara apagar la consola.",
  "Hay un problema con la memoria de la consola\no el dispositivo USB de almacenamiento.\n\nPonte en contacto con el servicio de atención al cliente\nde tu zona e indica el código de error. Para obtener\ninformación de contacto, consulta el folleto de información\nimportante o visita support.nintendo.com.",
  "Hay un problema con la memoria de la consola.\n\nPonte en contacto con el servicio de atención al cliente\nde tu zona e indica el código de error. Para obtener\ninformación de contacto, consulta el folleto de información\nimportante o visita support.nintendo.com.",
  "Hay un problema con la memoria de la consola.\n\nPonte en contacto con el servicio de atención al cliente\nde tu zona e indica el código de error. Para obtener\ninformación de contacto, consulta el folleto de información\nimportante o visita support.nintendo.com.",
  "Hay un problema con el dispositivo USB de almacenamiento.\n\nPonte en contacto con el fabricante del dispositivo.\nPara obtener información de contacto, consulta\nla documentación del dispositivo.",
  "El dispositivo USB de almacenamiento se ha desconectado.\nMantén pulsado el botón Power durante al menos cuatro\nsegundos para apagar la consola y, a continuación,\ncomprueba que el dispositivo esté conectado correctamente.\nSi el problema no se soluciona, es posible que el dispositivo\nUSB no esté recibiendo energía suficiente. Conecta un\nadaptador de corriente al dispositivo USB, o bien conecta\ndicho dispositivo a la consola Wii U mediante un cable USB Y.",
  "Se ha extraído el disco.\n\nMantén pulsado el botón Power\ndurante al menos cuatro segundos\npara apagar la consola."
  "No se ha podido leer el disco.\nEs posible que exista un problema con el lector de discos\no con el propio disco.\n\nPonte en contacto con el servicio de atención al cliente\nde tu zona e indica el código de error. Para obtener\ninformación de contacto, consulta el folleto de información\nimportante o visita support.nintendo.com.",
  "No se han podido guardar los datos.\nEl dispositivo USB de almacenamiento\nestá protegido contra escritura.\n\nConsulta la documentación\ndel dispositivo y desprotégelo.",
  "Hay un problema con el lector de discos.\n\nPonte en contacto con el servicio de atención al cliente\nde tu zona e indica el código de error. Para obtener\ninformación de contacto, consulta el folleto de información\nimportante o visita support.nintendo.com."
};

static const char* errorMessageDutch[] = {
  "Foutcode",
  "Er is een fout opgetreden.\n\nHoud de POWER-knop ten minste\nvier seconden ingedrukt om het\nsysteem uit te zetten.",
  "Er is een probleem met het systeemgeheugen\nof met het USB-opslagmedium.\n\nNeem contact op met de klantenservice en\nvermeld hierbij de foutcode.\nKijk in het Wii U-boekje met belangrijke informatie of op\nsupport.nintendo.com voor de juiste contactgegevens.",
  "Er is een probleem met het systeemgeheugen.\n\nNeem contact op met de klantenservice en\nvermeld hierbij de foutcode.\nKijk in het Wii U-boekje met belangrijke informatie of op\nsupport.nintendo.com voor de juiste contactgegevens.",
  "Er is een probleem met het systeemgeheugen.\n\nNeem contact op met de klantenservice en\nvermeld hierbij de foutcode.\nKijk in het Wii U-boekje met belangrijke informatie of op\nsupport.nintendo.com voor de juiste contactgegevens.",
  "Er is een probleem met het USB-opslagmedium.\n\nNeem contact op met de fabrikant van het apparaat.\nLees de bijbehorende documentatie voor\nde juiste contactgegevens.",
  "Het USB-opslagmedium is losgekoppeld. Houd de\nPOWER-knop ten minste vier seconden ingedrukt\nom het systeem uit te zetten, en zorg daarna dat\nhet opslagmedium juist is aangesloten.\n\nAls dit probleem zich blijft voordoen, krijgt het USB-\nopslagmedium mogelijk niet genoeg stroom. Gebruik een\nvoeding of een USB-Y-kabel, afhankelijk van het apparaat.",
  "De disk is verwijderd.\n\nHoud de POWER-knop ten minste\nvier seconden ingedrukt om het\nsysteem uit te zetten.",
  "De disk kan niet worden gelezen.\nEr is mogelijk een probleem met de diskdrive\nof met de disk zelf.\n\nNeem contact op met de klantenservice en vermeld\nhierbij de foutcode. Kijk in het Wii U-boekje met\nbelangrijke informatie of op support.nintendo.com\nvoor de juiste contactgegevens.",
  "De gegevens konden niet worden opgeslagen.\nHet USB-opslagmedium is tegen schrijven beveiligd.\n\nLees de handleiding van het opslagmedium en\nzet de schrijfbeveiliging uit.",
  "Er is een probleem met de diskdrive.\n\nNeem contact op met de klantenservice en vermeld\nhierbij de foutcode. Kijk in het Wii U-boekje met\nbelangrijke informatie of op support.nintendo.com\nvoor de juiste contactgegevens.",
};

static const char* errorMessageRussian[] = {
  "Код ошибки",
  "Произошла ошибка.\n\nНажмите и удерживайте кнопку POWER как минимум\nчетыре секунды, чтобы выключить консоль.",
  "Возникла проблема с памятью системы\nили запоминающим устройством USB.\n\nОбратитесь в местный центр технической\nподдержки клиентов и сообщите код ошибки.\nКонтактная информация в буклете\nк Wii U Важная информация или на веб-сайте\nsupport.nintendo.com.",
  "Возникла проблема с памятью системы.\n\nОбратитесь в местный центр технической\nподдержки клиентов и сообщите код ошибки.\nКонтактная информация в буклете\nк Wii U Важная информация или на веб-сайте\nsupport.nintendo.com.",
  "Возникла проблема с памятью системы.\n\nОбратитесь в местный центр технической\nподдержки клиентов и сообщите код ошибки.\nКонтактная информация в буклете\nк Wii U Важная информация или на веб-сайте\nsupport.nintendo.com.",
  "Возникла проблема с запоминающим устройством USB.\n\nОбратитесь к производителю устройства.\nКонтактную информацию вы найдете\nв руководстве к устройству.",
  "Запоминающее устройство USB отсоединено.\nНажмите и удерживайте кнопку POWER как минимум\nчетыре секунды, чтобы выключить консоль, затем\nубедитесь, что устройство подключено правильно.\n\nЕсли проблема сохраняется, возможно, запоминающее\nустройство USB не получает питание в достаточной мере.\nИспользуйте блок питания или Y-образный USB-кабель.",
  "Диск извлечен.\n\nНажмите и удерживайте кнопку POWER как минимум\nчетыре секунды, чтобы выключить консоль.",
  "Не удалось считать диск.\nВозможно, возникла проблема с дисководом\nили с самим диском.\n\nОбратитесь в местный центр технической поддержки\nклиентов и сообщите код ошибки. Контактная информация\nв буклете к Wii U Важная информация или на веб-сайте\nsupport.nintendo.com.",
  "Не удалось сохранить данные.\nЗапоминающее устройство USB\nзащищено от записи.\n\nСм. руководство к устройству USB\nи снимите с него защиту от записи.",
  "Возникла проблема с дисководом.\n\nОбратитесь в местный центр технической\nподдержки клиентов и сообщите код ошибки.\nКонтактная информация в буклете\nк Wii U Важная информация или на веб-сайте\nsupport.nintendo.com.",
};

static const char * errorMessagePortuguese[] = {
  "Código de erro",
  "Ocorreu um erro.\n\nMantenha premido o Botão POWER durante, pelo\nmenos, quatro segundos para desligar a consola.",
  "Existe um problema com a memória da consola\nou com o dispositivo de armazenamento USB.\n\nContacte o centro de assistência ao consumidor, \nreferindo o código de erro. Para informações de contacto, \nconsulte o folheto de Informações Importantes da Wii U \nou visite support.nintendo.com.\n",
  "Existe um problema com a memória da consola.\n\nContacte o centro de assistência ao consumidor, \nreferindo o código de erro. Para informações de contacto, \nconsulte o folheto de Informações Importantes da Wii U \nou visite support.nintendo.com.",
  "Existe um problema com a memória da consola.\n\nContacte o centro de assistência ao consumidor, \nreferindo o código de erro. Para informações de contacto, \nconsulte o folheto de Informações Importantes da Wii U \nou visite support.nintendo.com.",
  "Existe um problema com o \ndispositivo de armazenamento USB.\n\nContacte o fabricante do dispositivo.\nConsulte a documentação do dispositivo\npara obter informações de contacto.",
  "O dispositivo de armazenamento USB foi desligado.\nMantenha premido o Botão POWER durante, pelo menos,\nquatro segundos para desligar a consola e certifique-se\nde que o dispositivo se encontra ligado corretamente.\n\nSe o problema persistir, o dispositivo de armazenamento\nUSB poderá não estar a receber energia suficiente.\nUtilize um transformador ou um cabo USB Y, se disponíveis.",
  "O disco foi removido.\n\nMantenha premido o Botão POWER durante, pelo\nmenos, quatro segundos para desligar a consola.",
  "Não foi possível ler o disco.\nÉ possível que exista um problema com\no leitor de discos ou com o próprio disco.\n\nContacte o centro de assistência ao consumidor,\nreferindo o código de erro. Para informações de\ncontacto, consulte o folheto de Informações\nImportantes da Wii U ou visite support.nintendo.com.",
  "Não foi possível guardar os dados.\nO dispositivo de armazenamento USB\nestá protegido contra escrita.\n\nConsulte o manual do dispositivo e\ndesative a proteção contra escrita.",
  "Ocorreu um problema com o leitor de discos.\n\nContacte o centro de assistência ao consumidor,\nreferindo o código de erro. Para informações de\ncontacto, consulte o folheto de Informações\nImportantes da Wii U ou visite support.nintendo.com."
};

const uint8_t MessageIndexes[] = {
    0xA8, 0xF0, 0x03, 0x02, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0A, 0x00, 0x00, 0x00
};

//Not entirely accurate to original (according to Ghidra, but if Ghidra is accurate then idk what the devs at Nintendo were on when they decided to make like 3 different tables for no reason)
const char** EULanguageTable[] = {
  errorMessageJapanese,
  errorMessageEUEnglish,
  errorMessageEUFrench,
  errorMessageGerman,
  errorMessageItalian,
  errorMessageEUSpanish,
  errorMessageDutch,
  errorMessagePortuguese,
  errorMessageRussian,
};

const char* const reportErrType[] = {
	"Unknown",
	"General",
	"Corruption",
	"Fatal in system or USB",
	"Corruption SLC",
	"Corruption USB",
	"Storage removed",
	"Disc removed",
	"Write protect",
};

typedef struct Message_st {
  short lineCount;
  char msgline[9][MAX_ERROR_LINE_LENGTH];
  char errorCodeLine[MAX_ERROR_LINE_LENGTH];
  char version[64];
  char model[64];
  char serial[64];
  char csc[64];
};

typedef struct GetConsoleInfoArg {
  Message_st *msg;
  int errorCode;
};

typedef struct MessageLayout_st {
    float linePos[MAX_ERROR_MESSAGE_LINES][2]; // [line][0]=x, [line][1]=y]  offsets 0x00..0x47
    float footerX;               // offset 0x48
    float footerY;               // offset 0x4C
    float footerBottomY;         // offset 0x54
    /* ...possible padding/... */
} MessageLayout_st;

OSFatalError errInf;
int proc;

void someMem;

Message_st dispMsg;
MessageLayout_st tvMsgLayout;
MessageLayout_st drcMsgLayout;

//should be defined in an SCI header later. Obviously, this particular struct was not released to the public.
typedef struct SCILastError {
  char[16] version;
  char[16] csc;
  char[16] errorCode;
  OSTime time;
}

void reportInternal(OSFatalError *errInf, int UPID) {
    OSFatalErrorMessageType msgType = errInf->messageType;
      if (errInf->errorCode - 0x186ac8 < 0x2648) {
    if (msgType - OS_FATAL_ERROR_GENERAL < 9) goto report;
  }
  else if (msgType - OS_FATAL_ERROR_GENERAL < 2) goto report;
  msgType = OS_FATAL_ERROR_UNKOWN;

  report:
  OSReport("\n<><><><><><><> fatal error process called <><><><><><><>\n");
  OSReport("TYPE: %s(%d)\n", reportErrType[msgType], errInf->messageType);
  OSReport("CODE: %d\n", errInf->errorCode);
  OSReport("Process: %d\n", UPID);
  OSReport("Internal Code: %d\n", errInf->internalErrorCode);
  OSReport("Function %s, Line:%d\n\n", errInf->functionName, errInf->line);
  return;
}

uint32_t SCIGetSysProdArea(int* prodArea) {
    rval == __SCIReadSysConfig("cafe.language", 3, 4, prodArea);

}

//readMessage(Message_st *, OSFatalErrorInfo *, _SCICafeLanguage, unsigned int)
readMessage(Message_st *dispMsg, OSFatalErrorInfo *errInf, SCICafeLanguage language, SCIPlatformRegion region) {
    const char** table;
    char* cur;
    char msg;
    int errCodeHigh = errInf->errorCode / 10000;
    int errCodeLow = errInf->errorCode % 10000;
    int messageIndex = errCodeLow % 100;
    if (errCodeHigh == 160) && (errCodeLow - 200 < 9800) {
      OSFatalErrorMessageType msgType = errInf->messageType;
      if (msgType < OS_FATAL_ERROR_CORRUPTION) || ((OS_FATAL_ERROR_DISC|OS_FATAL_ERROR_CORRUPTION) < msgType) {
        SetDefaultMessage:
        messageIndex = 1;
      }
      else {
        messageIndex = MessageIndexes[msgType];
      }
    }
    else if (9 < messageIndex - 1) goto SetDefaultMessage;

    if (region = SCI_PLATFORM_REGION_JPN) {
      table = &errorMessageJapanese;
      cur = &errorMessageJapanese[message];
      msg = cur;
    }
    else if (region == SCI_PLATFORM_REGION_EUR) || (region == SCI_PLATFORM_REGION_AUS) {
      if (SCI_LANGUAGE_ENGLISH < language)
        if (language < SCI_LANGUAGE_CHINESE) {
          table = &EULanguageTable[language];
          cur = table[message];
          msg = cur;
          goto ProcessMessage;
        }
        if ((SCI_LANGUAGE_KOREAN < language) && (language < CAFE_LANGUAGE_TAIWANESE)) {
          table = &EULanguageTable[language];
          cur = table[message];
          msg = cur;
          goto ProcessMessage;
        }
        table = &errorMessageEUEnglish;
        cur = &errorMessageEUEnglish[message];
    }
    else if (language == SCI_LANGUAGE_FRENCH) {
      table = &errorMessageUSFrench;
      cur = &errorMessageUSFrench[message];
      msg = cur;
    }
    else if (language == SCI_LANGUAGE_SPANISH) {
      table = &errorMessageUSSpanish;
      cur = &errorMessageUSSpanish[message];
      msg = cur;
    }
    else if (language == SCI_LANGUAGE_PORTUGUESE) {
      table = &errorMessagePortuguese;
      cur = &errorMessagePortuguese[message];
      msg = cur;
    }
    else {
      table = &errorMessageUSEnglish;
      cur = &errorMessageUSEnglish[message];
      msg = cur;
    }

    ProcessMessage:
    int lineIndex = 0;
    messageIndex = 0;
    do {
      if (msg == '\0') {
        cur = table;
        sprintf(dispMsg->errorCodeLine, MAX_ERROR_LINE_LENGTH, "%s: %d-%04d", cur, errCodeHigh, errCodeLow);
        return;
      }
      if (msg == '\n') {
        messageIndex = messageIndex + 1;
        lineIndex = 0;
        if (8 < messageIndex) {
          cur = table;
          dispMsg->lineCount = messageIndex;
          sprintf(dispMsg->errorCodeLine, MAX_ERROR_LINE_LENGTH, "%s: %d-%04d", cur, errCodeHigh, errCodeLow);
          return;
        }
      }
        else {
          if (lineIndex < 0x400) {
            dispMsg->msgline[messageIndex][lineIndex] = msg;
          }
            lineIndex = lineIndex + 1;
          }
          cur = cur + 1;
          msg = *cur;

    } while (true);
 
}

//idk if this goes in screen.cpp or here
void calcPosition(MessageLayout_st *layout, _screenTarget screen) {
  int lineHeight = calcLineHeight(screen); // should return 53
  const double cdVal = 0.10000000149011612; //'const double val' idk what it's for
  double dVal = (double)(float)((dispMsg.lineCount + 2) * lineHeight);
  double centerY = calcCenterGridY(screen);
  dVal = (double)(float)(dval * 0.5);
  uint32_t fontSize = ScreenGetFontSize(screen);
  int index = 0;
  centerY = (double)(float)(centerY - (double)(float)(dVal / fontSize)) + cdVal;
  
  if (dispMsg.lineCount != 0) {
    do {
      centerY = (double)(float)centerY;
      uint32_t stringWidth = ScreenGetInputStringWidth(screen, dispMsg->msgline[index]);
      double centerX = calcCenterGridX(screen);
      fontSize = ScreenGetFontSize(screen);
      layout->linePos[index][0] = (float)(centerX + cdVal) - (float)stringWidth / (float)fontSize;
      layout->linePos[index][1] = (float)centerY;
      double lineHeight = calcLineHeightGrid(screen);
      index++;
      centerY = centerY + lineHeight;
    } while (index < dispMsg.lineCount);
  }
  centerX = calcCenterGridX(screen);
  stringWidth = ScreenGetInputStringWidth(screen, dispMsg.errorCodeLine);
  dStringWidth = (double)(float)stringWidth;
  layout->linePos[9][0] = (float)(centerX - (double)(float)dStringWidth / (double)(float)fontSize);
  centerY = calcCenterGridY(screen);
  lineHeight = calcLineHeightGrid(screen);
  fVal = (float)(lineHeight * 4.0 + centerY);
  dVal = (double)fVal;
  layout->linePos[9][1] = fVal;
  lineHeight = calcLineHeightGrid(screen); //why does it keep calling this
  layout->linePos[10][1] = (float)((double)(float)dVal + centerY) - cdVal;
  instructionSynchronize();
  return;
}

int SuspendBgDaemon(void) {
  nn::ndm::Initialize();
  nn::ndm::SuspendDaemonsAndDisconnect();
  return 0;
}

OSMutex SysInfoMutex;
GetSystemInformation(Message_st *msg) {
MCPSysProdSettings prodSettings;
MCPSystemVersion version;

 int32_t handle = MCP_Open();
 uint32_t res = MCP_GetSysProdSettings(handle, &prodSettings);
 if (res != 0) {
  OSReport("ERPRC: MCP_GetSystemVersion failed (%d)\n", res);
  MCP_Close(handle);
  return 0;
 }
 res = MCP_GetSystemVersion(handle, &version);
 if (res != 0) {
  OSReport("ERPRC: MCP_GetSystemVersion failed (%d)\n", res);
  MCP_Close(handle);
  return 0;
 }

 OSLockMutex(&SysInfoMutex);
 sprintf(msg->version, 0x40, "%u.%u.%u %s", version.major, version.minor, version.patch, version.region);
 sprintf(msg->model, 0x40, "%s", prodSettings.model_number);
 sprintf(msg->serial, 0x40, "%s", prodSettings.serial_number);
 OSUnlockMutex(&SysInfoMutex);
  MCP_Close(handle);
  return 1;
  
}

SCILastError lastErr;
int GetConsoleInformation(int intArg, GetConsoleInfoArg *args) {
  Message_st dispMsg = args->msg;
  
  #ifdef DEBUG
  if (intArg != 1) {
    OSPanic("error.cpp",0xe3,"Failed assertion intArg == 1");
  }
  if (args == NULL) {
    OSPanic("error.cpp",0xe4,"Failed assertion ptrArg != NULL");
  }
  #endif

  int res = GetSystemInformation(dispMsg);
  if (res != 0) {
    OSReport("ERRPC: System version: %s\n", dispMsg->version);
    OSReport("ERRPC: Serial number: %s\n", dispMsg->serial);
    OSReport("ERRPC: Model number: %s\n", dispMsg->model);
  }
  res = SCIGetConsoleStatusCode(char csc, 0x10, MEMAllocFromDefaultHeapEx, MEMFreeToDefaultHeap);
  if (res == 1) {
  OSLockMutex(&SysInfoMutex);
  sprintf(dispMsg->csc, 0x40, "%s", csc);
  OSUnlockMutex(&SysInfoMutex);
  OSReport("ERRPC: Console status code: %s\n", dispMsg->csc);
  sprintf(lastErr.errorCode, 0x10, "%03u-%04u", args->errorCode / 10000, args->errorCode % 10000);
  sprintf(lastErr.csc, 0x10, "%s", dispMsg->csc);
  sprintf(lastErr.version, 0x10, "%s", dispMsg->version);
  lastErr.time = OSGetTime();
  res = SCISetConsoleLastError(&lastErr);
  }
  else {
  OSReport("ERRPC: SCIGetConsoleStatusCode failed (%d)\n", res);
  sprintf(lastErr.errorCode, 0x10, "%03u-%04u", args->errorCode / 10000, args->errorCode % 10000);
  sprintf(lastErr.csc, 0x10, "%s", dispMsg->csc);
  sprintf(lastErr.version, 0x10, "%s", dispMsg->version);
  lastErr.time = OSGetTime();
  res = SCISetConsoleLastError(&lastErr);
  }
  if res != 1 {
    OSReport("ERPRC: SCISetConsoleLastError failed: rval=%d\n", res);
  }
  return 0;
}

//renderLayout(MessageLayout_st *, _screenTarget)
void renderLayout(MessageLayout_st *layout, _screenTarget screen) {
  int val = 0;
  if (dispMsg.lineCount != 0) {
    do {
    ScreenPutFontEx(layout->linePos[val][0], layout->linePos[val][1], screen, dispMsg->msgline[val]);
    val = val + 1;
  } while val < dispMsg.lineCount;
}
    ScreenPutFontEx(layout->linePos[9][0], layout->linePos[9][1], screen, dispMsg->msgline.errorCodeLine);
}

void renderConsoleInformation(MessageLayout_st *layout, _screenTarget screen) {
  std::string string //char?
  BOOL mutexRes = OSLockMutex(&SysInfoMutex);
  if (mutexRes != 0) {
    sprintf(string, 0x400, "① %s  ② %s  ③ %s  ④ %s", dispMsg.version, dispMsg.model, dispMsg.serial, dispMsg.csc);
    double gridX = calcCenterGridX(screen);
    uint32_t stringWidth = ScreenGetInputStringWidth(screen, string);
    uint32_t fontSize = ScreenGetFontSize(screen);
    //check this
    //stringCells is the number of character cells the string will occupy (I think)
    stringCells = (double)((float)((double)stringWidth / (double)fontSize));
    //check if linePos is actually a double
    double linePos = layout->linePos[10][1];
    layout->linePos[10][0] = stringCells;
    //check if string is actually a pointer in this call
    ScreenPutFontEx(stringCells, linePos, screen, &string);
    OSUnlockMutex(&SysInfoMutex);  
  }
  instructionSynchronize();
}


_SCIStatus SCIGetSystemProdArea
OSMutex mutex;

OSThread suspendDaemonsThread;
void* daemonsSuspendStack[0x4000];

OSThread getConsoleInfoThread;
void* consoleInfoStack[0x4000];

void ERROR_Display(void) {
    MEMHeapHandle heapHandle = MEMGetBaseHeapHandle(MEM_BASE_HEAP_FG);
    uint32_t allocSize = MEMGetAllocatableSizeForFrmHeapEx(heapHandle, 4);
    heapHandle = MEMAllocFromFrmHeapEx(heapHandle, allocSize, 4);
    heapHandle = MEMCreateExpHeapEx(heapHandle, allocSize, 0);
    FSAInit();
    nn::act::Initialize();
    OSGetCallArgs(&UPID &errInf, 0xd4);
    reportInternal(&errInf, UPID);
    ScreenInit();
    ScreenEnableEx(SCREEN_TARGET_TV, false);
    ScreenEnableEx(SCREEN_TARGET_DRC, false);
    ScrenFontInitEx(1,OS_SHAREDDATATYPE_FONT_STANDARD, 0x17,0,0);
    ScrenFontInitEx(0, OS_SHAREDDATATYPE_FONT_STANDARD, 0x23, 0, 0);
    void* tvBufAlloc = MEMAllocFromExpHeapEx(heapHandle, 0x708000, 0x100); //function before determines the size, but it always computes the same value, so we dont need to include it, just the constant value
    void* drcBufAlloc = MEMAllocFromExpHeapEx(heapHandle, 0x349000, 0x100); //
    ScreenSetTVBuffer(tvBufAlloc, 0x708000, 3);
    ScreenSetDRCBuffer(drcBufAlloc, drcBufSize, 1);
    __gh_memclr32(tvBufAlloc, 0x16); // ?
    __gh_memclr32(drcBufAlloc, 0x16); // ?
    memset(someMem, 0, 0x292);
    strncpy(dispMsg.version, "-.-.-", 0x40);
    strncpy(&dispMsg.model, "------------", 0x40);
    strncpy(&dispMsg.serial; "------------", 0x40);
    strncpy(&dispMsg.csc, "--------------", 0x40);
    OSInitMutex(&mutex);
    int res = SCIGetCafeLanguage(SCICafeLanguage &language);
    if (res != 0) || (SCIGetSystemProdArea(SCIPlatformRegion &region), val != 1) {
      language = SCI_CAFE_LANGUAGE_ENGLISH;
      region = SCI_PLATFORM_REGION_USA;
    };
    readMessage(&dispMsg, errInf, language, region);
    calcPosition(tvMsgLayout, SCREEN_TARGET_TV);
    calcPosition(drcMsgLayout, SCREEN_TARGET_DRC);
    OSGetCurrentThread();
    int32_t threadPriority = OSGetThreadPriority();
    OSCreateThread(&SuspendDaemonsThread, SuspendBgDaemon, 0, 0, daemonsSuspendStack, sizeof(daemonsSuspendStack), threadPriority + -1, 0);
    OSResumeThread(&SuspendDaemonsThread);
    GetConsoleInfoArg args.msg = &dispMsg;
    args.errorCode = errInf->errorCode;
    threadPriority = OSGetThreadPriority();
    OSCreateThread(&getConsoleInfoThread, GetConsoleInformation, 1, args, consoleInfoStack, sizeof(consoleInfoStack), threadPriority + 1, 0);
    OSResumeThread(&getConsoleInfoThread);
    uint32_t bufStoreTV = 0xff
    ScreenClearBufferEx(SCREEN_TARGET_TV, &bufStoreTV);
    uint32_t bufStoreDRC = 0xff;
    ScreenClearBufferEx(SCREEN_TARGET_DRC, &bufStoreDRC);
    ScreenEnableEx(SCREEN_TARGET_TV, true);
    ScreenEnableEx(SCREEN_TARGET_DRC, true);
    while (true) {
      bufStoreTV = 0xff;
      ScreenClearBufferEx(SCREEN_TARGET_TV, &bufStoreTV);
      bufStoreDRC = 0xff;
      ScreenClearBufferEx(SCREEN_TARGET_DRC, &bufStoreDRC);
      uint32_t TVFontColour = 0xffffffff;
      ScreenSetFontColorEx(SCREEN_TARGET_TV, &TVFontColour);
      uint32_t DRCFontColour = 0xffffffff;
      ScreenSetFontColorEx(SCREEN_TARGET_DRC, &TVFontColour);
      ScreenSetFontSize(SCREEN_TARGET_TV, 0x23);
      renderLayout(&tvMsgLayout, SCREEN_TARGET_TV);
      ScreenSetFontSize(SCREEN_TARGET_DRC, 0x17);
      renderLayout(&drcMsgLayout, SCREEN_TARGET_DRC);
      ScreenSetFontSize(SCREEN_TARGET_TV, 0x1c);
      renderConsoleInformation(&tvMsgLayout, SCREEN_TARGET_TV);
      ScreenSetFontSize(SCREEN_TARGET_DRC, 0x12);
      renderConsoleInformation(&drcMsgLayout, SCREEN_TARGET_DRC);
      ScreenFlipBuffersEx(SCREEN_TARGET_TV);
      ScreenFlipBuffersEx(SCREEN_TARGET_DRC);
      ScreenWaitForVsync();
    }

      (*MEMFreeToDefaultHeap)(tvBufAlloc);
      (*MEMFreeToDefaultHeap)(drcBufAlloc);
      ScreenFontShutdownEx(0);
      ScreenFontShutdownEx(1);
      ScreenShutdown();
      nn::ndm::Finalize();
      nn::ac::Finalize();
      nn::act::Finalize();
      FSAShutdown();
      return;
}
