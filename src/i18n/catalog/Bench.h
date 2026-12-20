#pragma once

#include "i18n/BeginCatalog.h"

namespace spirula::i18n::msg::bench {

SS_MSG(summary,
    EN("Measure Vulkan training speed"), JA("Vulkan の学習速度を測定"),
    ZH_HANS("测量 Vulkan 训练速度"), ZH_HANT("測量 Vulkan 訓練速度"), KO("Vulkan 학습 속도 측정"),
    DE("Vulkan-Trainingsgeschwindigkeit messen"), FR("Mesurer la vitesse d’entraînement Vulkan"),
    ES("Medir la velocidad de entrenamiento con Vulkan"), PT("Medir a velocidade de treino com Vulkan"),
    IT("Misura la velocità di addestramento con Vulkan"), NL("Vulkan-trainingssnelheid meten"),
    RU("Измерить скорость обучения на Vulkan"), TR("Vulkan eğitim hızını ölç"));

SS_MSG(device_mode,
    EN("Choose --device SELECTOR or --devices all. The latter needs an output folder."),
    JA("--device SELECTOR または --devices all を指定します。後者には出力フォルダが必要です。"),
    ZH_HANS("请选择 --device SELECTOR 或 --devices all。后者需要输出文件夹。"),
    ZH_HANT("請選擇 --device SELECTOR 或 --devices all。後者需要輸出資料夾。"),
    KO("--device SELECTOR 또는 --devices all을 지정하세요. 후자는 출력 폴더가 필요합니다."),
    DE("--device SELECTOR oder --devices all wählen. Letzteres benötigt einen Ausgabeordner."),
    FR("Choisissez --device SELECTOR ou --devices all, qui nécessite un dossier de sortie."),
    ES("Elija --device SELECTOR o --devices all. La segunda opción requiere una carpeta de salida."),
    PT("Escolha --device SELECTOR ou --devices all. A segunda opção precisa de uma pasta de saída."),
    IT("Scegli --device SELECTOR o --devices all. La seconda opzione richiede una cartella di output."),
    NL("Kies --device SELECTOR of --devices all. Voor de laatste is een uitvoermap nodig."),
    RU("Укажите --device SELECTOR или --devices all. Во втором случае нужна папка вывода."),
    TR("--device SELECTOR veya --devices all seçin. İkincisi bir çıktı klasörü gerektirir."));

SS_MSG(settings_help,
    EN("--preset NAME sets the base; --config FILE loads saved settings. Training flags override the file."),
    JA("--preset NAME で基本設定を選び、--config FILE で保存した設定を読み込みます。学習フラグが優先されます。"),
    ZH_HANS("--preset NAME 设置基础预设；--config FILE 加载保存的设置。训练参数优先。"),
    ZH_HANT("--preset NAME 設定基礎預設；--config FILE 載入已儲存的設定。訓練參數優先。"),
    KO("--preset NAME은 기본값을, --config FILE은 저장된 설정을 지정합니다. 학습 옵션이 우선합니다."),
    DE("--preset NAME wählt die Basis, --config FILE lädt Einstellungen. Trainingsoptionen haben Vorrang."),
    FR("--preset NAME fixe la base, --config FILE charge les réglages. Les options d’entraînement priment."),
    ES("--preset NAME fija la base y --config FILE carga los ajustes. Las opciones de entrenamiento prevalecen."),
    PT("--preset NAME define a base e --config FILE carrega as configurações. As opções de treino têm prioridade."),
    IT("--preset NAME sceglie la base, --config FILE carica le impostazioni. Le opzioni di addestramento prevalgono."),
    NL("--preset NAME kiest de basis, --config FILE laadt instellingen. Trainopties gaan voor."),
    RU("--preset NAME задаёт основу, --config FILE загружает настройки. Параметры обучения важнее файла."),
    TR("--preset NAME temeli seçer, --config FILE ayarları yükler. Eğitim seçenekleri dosyayı geçersiz kılar."));

SS_MSG(counts_help,
    EN("--cap-max sets the high count. --low-splats defaults to 1M, or half the cap if it is 1M or less."),
    JA("--cap-max が上限です。--low-splats は既定で 100 万、上限が 100 万以下ならその半分です。"),
    ZH_HANS("--cap-max 设置较高数量。--low-splats 默认为 100 万；上限不超过 100 万时取其一半。"),
    ZH_HANT("--cap-max 設定較高數量。--low-splats 預設為 100 萬；上限不超過 100 萬時取其一半。"),
    KO("--cap-max는 큰 수를 지정합니다. --low-splats 기본값은 100만이며, 상한이 100만 이하면 그 절반입니다."),
    DE("--cap-max setzt die höhere Zahl. --low-splats ist 1 Mio. oder die halbe Obergrenze bei höchstens 1 Mio."),
    FR("--cap-max fixe le maximum. --low-splats vaut 1 M, ou la moitié du maximum s’il ne dépasse pas 1 M."),
    ES("--cap-max fija el máximo. --low-splats vale 1 M, o la mitad si el máximo no supera 1 M."),
    PT("--cap-max define o máximo. --low-splats vale 1 M ou metade do máximo se não exceder 1 M."),
    IT("--cap-max fissa il massimo. --low-splats vale 1 M o metà del massimo se non supera 1 M."),
    NL("--cap-max stelt het maximum in. --low-splats is 1 M of de helft als het maximum hoogstens 1 M is."),
    RU("--cap-max задаёт максимум. --low-splats — 1 млн или половина максимума, если он не превышает 1 млн."),
    TR("--cap-max üst sınırdır. --low-splats 1 M, üst sınır en fazla 1 M ise onun yarısıdır."));

SS_MSG(window_help,
    EN("Per count: --warmup {0} untimed steps, then --steps {1} timed steps, with up to --views {2} views."),
    JA("各計測: --warmup {0} ステップの後、--steps {1} ステップを最大 --views {2} ビューで測定。"),
    ZH_HANS("每个数量：先预热 --warmup {0} 步，再计时 --steps {1} 步，最多使用 --views {2} 个视图。"),
    ZH_HANT("每個數量：先暖機 --warmup {0} 步，再計時 --steps {1} 步，最多使用 --views {2} 個視圖。"),
    KO("각 수량: --warmup {0} 준비 단계 후 --steps {1} 측정 단계, 최대 --views {2} 뷰."),
    DE("Je Anzahl: --warmup {0} Schritte ohne und --steps {1} mit Zeitmessung, bis zu --views {2} Ansichten."),
    FR("Par mesure : --warmup {0} étapes sans chrono, puis --steps {1} avec, sur au plus --views {2} vues."),
    ES("Por medida: --warmup {0} pasos sin cronometrar y --steps {1} cronometrados, hasta --views {2} vistas."),
    PT("Por medida: --warmup {0} passos sem cronometrar e --steps {1} cronometrados, até --views {2} vistas."),
    IT("Per misura: --warmup {0} passi non cronometrati, poi --steps {1} cronometrati, fino a --views {2} viste."),
    NL("Per meting: --warmup {0} stappen zonder en --steps {1} met tijdmeting, tot --views {2} weergaven."),
    RU("На замер: --warmup {0} шагов разогрева, --steps {1} шагов замера, до --views {2} видов."),
    TR("Her ölçüm: --warmup {0} ısınma, --steps {1} ölçüm adımı ve en çok --views {2} görünüm."));

SS_MSG(output_help,
    EN("Use -o PATH for a JSON file or a folder (all devices). Keep output outside the dataset."),
    JA("-o PATH で JSON ファイル、全デバイスならフォルダを指定します。データセット外を選んでください。"),
    ZH_HANS("使用 -o PATH 指定 JSON 文件；测量所有设备时指定文件夹。输出应在数据集之外。"),
    ZH_HANT("使用 -o PATH 指定 JSON 檔案；測量所有裝置時指定資料夾。輸出應在資料集之外。"),
    KO("-o PATH로 JSON 파일을, 모든 장치에는 폴더를 지정하세요. 데이터셋 외부에 저장하세요."),
    DE("Mit -o PATH eine JSON-Datei oder einen Ordner (alle Geräte) außerhalb des Datensatzes wählen."),
    FR("Avec -o PATH, choisissez un fichier JSON ou un dossier (tous les appareils), hors du jeu de données."),
    ES("Use -o PATH para un archivo JSON o una carpeta (todos los dispositivos), fuera del conjunto de datos."),
    PT("Use -o PATH para um arquivo JSON ou uma pasta (todos os dispositivos), fora do conjunto de dados."),
    IT("Usa -o PATH per un file JSON o una cartella (tutti i dispositivi) fuori dal set di dati."),
    NL("Gebruik -o PATH voor een JSON-bestand of map (alle apparaten) buiten de dataset."),
    RU("Укажите -o PATH: файл JSON или папку (все устройства) за пределами набора данных."),
    TR("-o PATH ile veri kümesi dışında bir JSON dosyası veya klasör (tüm aygıtlar) seçin."));

SS_MSG(dataset_required,
    EN("Specify the dataset folder before the flags."), JA("フラグの前にデータセットのフォルダを指定してください。"),
    ZH_HANS("请在参数之前指定数据集文件夹。"), ZH_HANT("請在參數之前指定資料集資料夾。"), KO("옵션 앞에 데이터셋 폴더를 지정하세요."),
    DE("Den Datensatzordner vor den Optionen angeben."), FR("Indiquez le dossier des données avant les options."),
    ES("Indique la carpeta del conjunto de datos antes de las opciones."), PT("Informe a pasta do conjunto de dados antes das opções."),
    IT("Indica la cartella del set di dati prima delle opzioni."), NL("Geef de datasetmap vóór de opties op."),
    RU("Укажите папку набора данных перед параметрами."), TR("Seçeneklerden önce veri kümesi klasörünü belirtin."));

SS_MSG(bad_config,
    EN("No training settings in {0}."), JA("{0} に学習設定がありません。"),
    ZH_HANS("{0} 中没有训练设置。"), ZH_HANT("{0} 中沒有訓練設定。"), KO("{0}에 학습 설정이 없습니다."),
    DE("Keine Trainingseinstellungen in {0}."), FR("Aucun réglage d’entraînement dans {0}."),
    ES("No hay ajustes de entrenamiento en {0}."), PT("Não há configurações de treino em {0}."),
    IT("Nessuna impostazione di addestramento in {0}."), NL("Geen trainingsinstellingen in {0}."),
    RU("В {0} нет настроек обучения."), TR("{0} içinde eğitim ayarı yok."));

SS_MSG(seed_only,
    EN("This probe starts from seed points, not --resume or --init-ply."),
    JA("この測定は --resume や --init-ply ではなく、初期点から始めます。"),
    ZH_HANS("此测量从初始点开始，不支持 --resume 或 --init-ply。"), ZH_HANT("此測量從初始點開始，不支援 --resume 或 --init-ply。"),
    KO("이 측정은 초기 점에서 시작하며 --resume 또는 --init-ply를 사용하지 않습니다."),
    DE("Die Messung beginnt mit Startpunkten, nicht mit --resume oder --init-ply."),
    FR("La mesure démarre des points initiaux, sans --resume ni --init-ply."),
    ES("La prueba empieza con los puntos iniciales, no con --resume ni --init-ply."),
    PT("A medição parte dos pontos iniciais, não de --resume ou --init-ply."),
    IT("La misura parte dai punti iniziali, non da --resume o --init-ply."),
    NL("De meting start met beginpunten, niet met --resume of --init-ply."),
    RU("Замер начинается с исходных точек, без --resume и --init-ply."),
    TR("Ölçüm --resume veya --init-ply ile değil, başlangıç noktalarıyla başlar."));

SS_MSG(bad_counts,
    EN("Use 0 < --low-splats < --cap-max."), JA("0 < --low-splats < --cap-max を指定してください。"),
    ZH_HANS("请使用 0 < --low-splats < --cap-max。"), ZH_HANT("請使用 0 < --low-splats < --cap-max。"), KO("0 < --low-splats < --cap-max를 사용하세요."),
    DE("0 < --low-splats < --cap-max angeben."), FR("Utilisez 0 < --low-splats < --cap-max."),
    ES("Use 0 < --low-splats < --cap-max."), PT("Use 0 < --low-splats < --cap-max."),
    IT("Usa 0 < --low-splats < --cap-max."), NL("Gebruik 0 < --low-splats < --cap-max."),
    RU("Задайте 0 < --low-splats < --cap-max."), TR("0 < --low-splats < --cap-max kullanın."));

SS_MSG(bad_window,
    EN("Use positive --views, --warmup and --steps. Warmup plus steps must fit in --num-iterations."),
    JA("--views、--warmup、--steps は正の値にします。合計ステップ数は --num-iterations 以下です。"),
    ZH_HANS("--views、--warmup 和 --steps 必须为正数。预热与计时步数之和不能超过 --num-iterations。"),
    ZH_HANT("--views、--warmup 和 --steps 必須為正數。暖機與計時步數之和不能超過 --num-iterations。"),
    KO("--views, --warmup, --steps는 양수여야 합니다. 단계 합계는 --num-iterations 이하여야 합니다."),
    DE("--views, --warmup und --steps müssen positiv sein. Die Summe der Schritte darf --num-iterations nicht übersteigen."),
    FR("--views, --warmup et --steps doivent être positifs. La somme des étapes ne doit pas dépasser --num-iterations."),
    ES("--views, --warmup y --steps deben ser positivos. La suma de pasos no debe superar --num-iterations."),
    PT("--views, --warmup e --steps devem ser positivos. A soma dos passos não pode passar de --num-iterations."),
    IT("--views, --warmup e --steps devono essere positivi. La somma dei passi non deve superare --num-iterations."),
    NL("--views, --warmup en --steps moeten positief zijn. Het totaal moet binnen --num-iterations passen."),
    RU("--views, --warmup и --steps должны быть больше нуля. Сумма шагов не должна превышать --num-iterations."),
    TR("--views, --warmup ve --steps pozitif olmalı. Adımların toplamı --num-iterations değerini aşmamalı."));

SS_MSG(no_devices,
    EN("No usable Vulkan device with a UUID found."), JA("UUID がある使用可能な Vulkan デバイスが見つかりません。"),
    ZH_HANS("未找到具有 UUID 的可用 Vulkan 设备。"), ZH_HANT("找不到具有 UUID 的可用 Vulkan 裝置。"), KO("UUID가 있는 사용 가능한 Vulkan 장치가 없습니다."),
    DE("Kein nutzbares Vulkan-Gerät mit UUID gefunden."), FR("Aucun appareil Vulkan utilisable avec UUID."),
    ES("No se encontró un dispositivo Vulkan utilizable con UUID."), PT("Nenhum dispositivo Vulkan utilizável com UUID foi encontrado."),
    IT("Nessun dispositivo Vulkan utilizzabile con UUID."), NL("Geen bruikbaar Vulkan-apparaat met UUID gevonden."),
    RU("Не найдено подходящее устройство Vulkan с UUID."), TR("UUID taşıyan kullanılabilir Vulkan aygıtı bulunamadı."));

SS_MSG(no_views,
    EN("No training views in the dataset."), JA("データセットに学習ビューがありません。"),
    ZH_HANS("数据集中没有训练视图。"), ZH_HANT("資料集中沒有訓練視圖。"), KO("데이터셋에 학습 뷰가 없습니다."),
    DE("Keine Trainingsansichten im Datensatz."), FR("Aucune vue d’entraînement dans le jeu de données."),
    ES("No hay vistas de entrenamiento en el conjunto de datos."), PT("Não há vistas de treino no conjunto de dados."),
    IT("Nessuna vista di addestramento nel set di dati."), NL("Geen trainingsweergaven in de dataset."),
    RU("В наборе данных нет видов для обучения."), TR("Veri kümesinde eğitim görünümü yok."));

SS_MSG(roi_needs_output,
    EN("Region masks need -o to write outside the dataset."), JA("領域マスクをデータセット外に保存するには -o が必要です。"),
    ZH_HANS("区域遮罩需要用 -o 指定数据集之外的输出。"), ZH_HANT("區域遮罩需要用 -o 指定資料集之外的輸出。"), KO("영역 마스크를 데이터셋 외부에 저장하려면 -o가 필요합니다."),
    DE("Bereichsmasken benötigen -o für die Ausgabe außerhalb des Datensatzes."), FR("Les masques de région nécessitent -o pour écrire hors du jeu de données."),
    ES("Las máscaras de región requieren -o para escribir fuera del conjunto de datos."), PT("As máscaras de região precisam de -o para gravar fora do conjunto de dados."),
    IT("Le maschere di regione richiedono -o per scrivere fuori dal set di dati."), NL("Regiomaskers vereisen -o voor uitvoer buiten de dataset."),
    RU("Для записи масок области вне набора данных нужен -o."), TR("Bölge maskelerini veri kümesi dışına yazmak için -o gerekir."));

SS_MSG(output_inside,
    EN("Output must be outside the dataset: {0}"), JA("出力先はデータセット外にしてください: {0}"),
    ZH_HANS("输出位置必须在数据集之外：{0}"), ZH_HANT("輸出位置必須在資料集之外：{0}"), KO("출력 경로는 데이터셋 외부여야 합니다: {0}"),
    DE("Ausgabe muss außerhalb des Datensatzes liegen: {0}"), FR("La sortie doit être hors du jeu de données : {0}"),
    ES("La salida debe estar fuera del conjunto de datos: {0}"), PT("A saída deve estar fora do conjunto de dados: {0}"),
    IT("L’output deve essere fuori dal set di dati: {0}"), NL("Uitvoer moet buiten de dataset staan: {0}"),
    RU("Путь вывода должен быть вне набора данных: {0}"), TR("Çıktı veri kümesi dışında olmalı: {0}"));

SS_MSG(measuring,
    EN("Measuring splats: {0}"), JA("測定するスプラット: {0}"),
    ZH_HANS("测量点数：{0}"), ZH_HANT("測量點數：{0}"), KO("측정 스플랫: {0}"),
    DE("Messung: Splats: {0}"), FR("Mesure : splats : {0}"),
    ES("Medición: splats: {0}"), PT("Medição: splats: {0}"),
    IT("Misura: splat: {0}"), NL("Meting: splats: {0}"),
    RU("Замер: сплаты: {0}"), TR("Ölçüm: splat: {0}"));

SS_MSG(wrong_splats,
    EN("Splat count is {0}; expected {1}."), JA("スプラット数は {0} です。必要な数: {1}。"),
    ZH_HANS("实际点数为 {0}；预期为 {1}。"), ZH_HANT("實際點數為 {0}；預期為 {1}。"), KO("스플랫 수: {0}, 예상: {1}."),
    DE("Splat-Anzahl: {0}; erwartet: {1}."), FR("Nombre de splats : {0} ; attendu : {1}."),
    ES("Cantidad de splats: {0}; esperada: {1}."), PT("Quantidade de splats: {0}; esperada: {1}."),
    IT("Numero di splat: {0}; previsto: {1}."), NL("Aantal splats: {0}; verwacht: {1}."),
    RU("Число сплатов: {0}; ожидается: {1}."), TR("Splat sayısı: {0}; beklenen: {1}."));

SS_MSG(write_error,
    EN("Could not write benchmark output: {0}"), JA("測定結果を書き込めません: {0}"),
    ZH_HANS("无法写入测量结果：{0}"), ZH_HANT("無法寫入測量結果：{0}"), KO("측정 결과를 쓸 수 없습니다: {0}"),
    DE("Messergebnis konnte nicht geschrieben werden: {0}"), FR("Impossible d’écrire le résultat : {0}"),
    ES("No se pudo escribir el resultado: {0}"), PT("Não foi possível gravar o resultado: {0}"),
    IT("Impossibile scrivere il risultato: {0}"), NL("Kon meetresultaat niet schrijven: {0}"),
    RU("Не удалось записать результат замера: {0}"), TR("Ölçüm sonucu yazılamadı: {0}"));

SS_MSG(device_failed,
    EN("Benchmark failed for {0} (exit status {1})."), JA("{0} の測定に失敗しました (終了コード {1})。"),
    ZH_HANS("{0} 测量失败（退出代码 {1}）。"), ZH_HANT("{0} 測量失敗（結束代碼 {1}）。"), KO("{0} 측정 실패(종료 코드 {1})."),
    DE("Messung für {0} fehlgeschlagen (Status {1})."), FR("Échec de la mesure pour {0} (code {1})."),
    ES("Falló la medición de {0} (código {1})."), PT("A medição de {0} falhou (código {1})."),
    IT("Misura non riuscita per {0} (codice {1})."), NL("Meting mislukt voor {0} (afsluitcode {1})."),
    RU("Не удалось выполнить замер для {0} (код выхода {1})."), TR("{0} için ölçüm başarısız (çıkış kodu {1})."));

SS_MSG(invalid_timing,
    EN("No valid step timing measured."), JA("有効なステップ時間を測定できませんでした。"),
    ZH_HANS("未测得有效的单步时间。"), ZH_HANT("未測得有效的單步時間。"), KO("유효한 단계 시간을 측정하지 못했습니다."),
    DE("Keine gültige Schrittzeit gemessen."), FR("Aucune durée d’étape valide mesurée."),
    ES("No se midió un tiempo por paso válido."), PT("Não foi medido um tempo por passo válido."),
    IT("Nessun tempo per passo valido misurato."), NL("Geen geldige staptijd gemeten."),
    RU("Не удалось измерить время шага."), TR("Geçerli adım süresi ölçülemedi."));

}  // namespace spirula::i18n::msg::bench

#include "i18n/EndCatalog.h"
