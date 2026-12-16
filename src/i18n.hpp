#pragma once
#include "config.hpp"
#include <string>

namespace porosha {
// Keep visible UI strings together. Config language IDs are a stable wire format.
enum Language { English=0, Russian=1, Kazakh=2 };
enum class T {
    Weather, Effects, System, Terrain, Snow, Rain, Leaves, Blossom, Precipitation, Motion, Intensity, Opacity, ParticleSize, Wind, FallSpeed, Calm, Off, Pixels, Fps, Paused, ScreenPaused, Battery, OverlayError, OverlayCaption, Minimize, Hide, CloseButton, Accumulation, WindowDrops, WindowSnow, Ground, Sweep, Depth, Melt, LeafFade, PetalFade, BankHeight, LayerHeight, Seasonal, SeasonMode, Auto, None, NewYear, Halloween, Snowmen, SnowOnly, HoverSnowman, CalendarHint, DisplayPerformance, DisplayOn, AllScreens, Display, Primary, Framerate, Quality, EcoQuality, Balanced, High, Overlay, Behind, Taskbar, OverFullscreen, BatteryLimit, RefreshHint, BatteryHint, ResetButton, ResetTitle, ResetDetail, ResetConfirm, Cancel, WallpaperRelief, WallpaperSnow, WallpaperRead, WallpaperOff, Computing, ReliefActive1, ReliefActive2, ReliefBlocked1, ReliefBlocked2, ReliefFailed1, ReliefFailed2, ReliefPrompt1, ReliefPrompt2, VerticalShift, ExtraLedge, LedgeOn, LeftInset, TopInset, LedgeWidth, OverlayRetry, NoTray, IniCorrupt, IniLocked, Saving, LocalIni, Imported, ImportInvalid, Retry, Resume, Pause, Clear, ClearDrops, Tray, Quit, Language, OpenSettings, TrayClick, MatchRefresh, Displays, StartError, MemoryError,
    Count
};
inline constexpr const wchar_t *AppName=L"Floevale";
inline constexpr const wchar_t *Release=L"2.1";
inline constexpr const wchar_t *ININame=L"Floevale.ini";
inline constexpr const wchar_t *LegacyINI=L"Porosha.ini";
inline constexpr const wchar_t *languageNames[]={L"English",L"Русский",L"Қазақша"};
inline constexpr const wchar_t *languageTags[]={L"EN",L"RU",L"KK"};
inline constexpr const wchar_t *translations[][3]={
    {L"Weather", L"Погода", L"Ауа райы"}, // Weather
    {L"Effects", L"Эффекты", L"Әсерлер"}, // Effects
    {L"System", L"Система", L"Жүйе"}, // System
    {L"Terrain", L"Рельеф", L"Бедер"}, // Terrain
    {L"Snow", L"Снег", L"Қар"}, // Snow
    {L"Rain", L"Дождь", L"Жаңбыр"}, // Rain
    {L"Leaves", L"Листья", L"Жапырақтар"}, // Leaves
    {L"Blossom", L"Сакура", L"Сакура"}, // Blossom
    {L"Precipitation", L"Осадки", L"Жауын-шашын"}, // Precipitation
    {L"Motion & appearance", L"Движение и вид", L"Қозғалыс пен көрініс"}, // Motion
    {L"Intensity", L"Интенсивность", L"Қарқын"}, // Intensity
    {L"Opacity", L"Непрозрачность", L"Мөлдір еместік"}, // Opacity
    {L"Particle size", L"Размер частиц", L"Бөлшек өлшемі"}, // ParticleSize
    {L"Wind", L"Ветер", L"Жел"}, // Wind
    {L"Fall speed", L"Скорость падения", L"Түсу жылдамдығы"}, // FallSpeed
    {L"Calm", L"Штиль", L"Тымық"}, // Calm
    {L"Off", L"Выкл.", L"Өшірулі"}, // Off
    {L"px", L"пкс", L"пикс."}, // Pixels
    {L"fps", L"к/с", L"кадр/с"}, // Fps
    {L"Paused", L"На паузе", L"Кідіртілді"}, // Paused
    {L"Paused for fullscreen", L"Пауза: весь экран", L"Толық экранда кідіртілді"}, // ScreenPaused
    {L"Battery saver", L"Экономия", L"Қуат үнемдеу"}, // Battery
    {L"Overlay unavailable", L"Слой недоступен", L"Қабат қолжетімсіз"}, // OverlayError
    {L"Weather overlay", L"Слой осадков", L"Жауын-шашын қабаты"}, // OverlayCaption
    {L"Minimize", L"Свернуть", L"Жию"}, // Minimize
    {L"Hide to tray", L"В трей", L"Трейге жасыру"}, // Hide
    {L"Hide window", L"Скрыть окно", L"Терезені жасыру"}, // CloseButton
    {L"Accumulation", L"Накопление", L"Жиналу"}, // Accumulation
    {L"Drops on windows", L"Капли на окнах", L"Терезедегі тамшылар"}, // WindowDrops
    {L"On windows", L"На окнах", L"Терезелерде"}, // WindowSnow
    {L"Screen bottom", L"Внизу экрана", L"Экранның төменгі шеті"}, // Ground
    {L"Brush with cursor", L"Смахивать мышью", L"Меңзермен сыпыру"}, // Sweep
    {L"Depth layers", L"Разная глубина", L"Тереңдік қабаттары"}, // Depth
    {L"Melt speed", L"Скорость таяния", L"Еру жылдамдығы"}, // Melt
    {L"Leaf fade", L"Увядание листьев", L"Жапырақтың солуы"}, // LeafFade
    {L"Petal fade", L"Увядание лепестков", L"Күлтенің солуы"}, // PetalFade
    {L"Drift height", L"Высота сугроба", L"Қар үйіндісінің биіктігі"}, // BankHeight
    {L"Layer height", L"Высота слоя", L"Қабат биіктігі"}, // LayerHeight
    {L"Seasonal decorations", L"Сезонные украшения", L"Маусымдық безендіру"}, // Seasonal
    {L"Decorations", L"Оформление", L"Безендіру"}, // SeasonMode
    {L"Auto", L"Авто", L"Авто"}, // Auto
    {L"None", L"Нет", L"Жоқ"}, // None
    {L"New Year", L"Новый год", L"Жаңа жыл"}, // NewYear
    {L"Halloween", L"Хеллоуин", L"Хэллоуин"}, // Halloween
    {L"Snowmen & snowballs", L"Снеговики и снежки", L"Аққалалар мен қар кесектері"}, // Snowmen
    {L"Decorations and snowmen are available in Snow mode.", L"Украшения и снеговики доступны только в режиме «Снег».", L"Безендіру мен аққалалар тек «Қар» режимінде қолжетімді."}, // SnowOnly
    {L"Hover over a snowman to toss a snowball.", L"Задержи курсор на снеговике, чтобы бросить снежок.", L"Қар кесегін лақтыру үшін меңзерді аққала үстінде ұстап тұр."}, // HoverSnowman
    {L"Auto: tree Dec 1 – Jan 8; pumpkins Oct 30–31.", L"Авто: ёлка 1 декабря – 8 января; тыквы 30–31 октября.", L"Авто: шырша 1 желтоқсан – 8 қаңтар, асқабақ 30–31 қазан."}, // CalendarHint
    {L"Displays & performance", L"Экраны и быстродействие", L"Экрандар мен өнімділік"}, // DisplayPerformance
    {L"Show on", L"Показывать на", L"Көрсету"}, // DisplayOn
    {L"All displays", L"Все экраны", L"Барлық экрандар"}, // AllScreens
    {L"Display", L"Экран", L"Экран"}, // Display
    {L"primary", L"основной", L"негізгі"}, // Primary
    {L"Frame rate", L"Частота кадров", L"Кадр жиілігі"}, // Framerate
    {L"Quality", L"Качество", L"Сапа"}, // Quality
    {L"Efficient", L"Экономное", L"Үнемді"}, // EcoQuality
    {L"Balanced", L"Баланс", L"Теңгерімді"}, // Balanced
    {L"High", L"Высокое", L"Жоғары"}, // High
    {L"Overlay behavior", L"Поведение слоя", L"Қабаттың әрекеті"}, // Overlay
    {L"Behind windows", L"За окнами", L"Терезелердің артында"}, // Behind
    {L"Behind taskbar", L"За панелью задач", L"Тапсырмалар тақтасының артында"}, // Taskbar
    {L"Above fullscreen", L"Поверх полного экрана", L"Толық экранның үстінде"}, // OverFullscreen
    {L"Limit on battery", L"Экономия от батареи", L"Батареямен жұмыс істегенде шектеу"}, // BatteryLimit
    {L"Auto follows the display, up to 165 fps.", L"Авто: по частоте экрана, до 165 к/с.", L"Авто: экран жиілігіне сай, 165 кадр/с дейін."}, // RefreshHint
    {L"Battery saver caps the rate at 20 fps.", L"От батареи: до 20 к/с в режиме экономии.", L"Қуат үнемдеу режимінде: 20 кадр/с дейін."}, // BatteryHint
    {L"Reset settings", L"Сбросить настройки", L"Әдепкіге қайтару"}, // ResetButton
    {L"Reset settings?", L"Сбросить настройки?", L"Әдепкіге қайтару керек пе?"}, // ResetTitle
    {L"Weather, effects and display settings return to their defaults. Your language stays the same.", L"Погода, эффекты и экраны вернутся к исходным настройкам. Язык не изменится.", L"Ауа райы, әсерлер және экрандар бастапқы баптауларға қайтады. Тіл өзгермейді."}, // ResetDetail
    {L"Reset", L"Сбросить", L"Қайтару"}, // ResetConfirm
    {L"Cancel", L"Отмена", L"Бас тарту"}, // Cancel
    {L"Wallpaper relief", L"Рельеф обоев", L"Тұсқағаз бедері"}, // WallpaperRelief
    {L"Snow along the skyline", L"Снег на контуре обоев", L"Тұсқағаз жиегіне қар жинау"}, // WallpaperSnow
    {L"Read wallpaper", L"Прочитать обои", L"Тұсқағазды оқу"}, // WallpaperRead
    {L"Disable", L"Отключить", L"Өшіру"}, // WallpaperOff
    {L"Reading…", L"Расчёт…", L"Оқылып жатыр…"}, // Computing
    {L"Contour ready for the primary display, for this session.", L"Контур основного экрана рассчитан на этот запуск.", L"Негізгі экранның жиегі осы сеансқа есептелді."}, // ReliefActive1
    {L"Works best with a clear skyline.", L"Лучше всего работает с чётким горизонтом.", L"Көкжиек анық көрінсе, жақсы жұмыс істейді."}, // ReliefActive2
    {L"Select Snow and the primary display, or all displays.", L"Выбери «Снег» и основной экран или все экраны.", L"«Қар» режимін және негізгі не барлық экранды таңда."}, // ReliefBlocked1
    {L"Nothing is read until you press the button.", L"Обои не читаются без нажатия кнопки.", L"Түймені баспайынша, тұсқағаз оқылмайды."}, // ReliefBlocked2
    {L"No contour found. Try a local JPG, PNG or BMP.", L"Контур не найден. Нужен локальный JPG, PNG или BMP.", L"Жиек табылмады. Жергілікті JPG, PNG не BMP қажет."}, // ReliefFailed1
    {L"Cloud files, links and files above 24 MB are skipped.", L"Файлы в облаке, ссылки и файлы больше 24 МБ пропускаются.", L"Бұлттағы файлдар, сілтемелер және 24 МБ-тан үлкен файлдар өткізілмейді."}, // ReliefFailed2
    {L"Reads only the current local wallpaper for the primary display.", L"Читает только текущие локальные обои основного экрана.", L"Тек негізгі экранның ағымдағы жергілікті тұсқағазы оқылады."}, // ReliefPrompt1
    {L"No screen capture, copies or network traffic.", L"Без снимков, копий обоев или передачи в сеть.", L"Экран түсірілмейді, көшірме жасалмайды, желіге жіберілмейді."}, // ReliefPrompt2
    {L"Vertical offset", L"Сдвиг по вертикали", L"Тік ығысу"}, // VerticalShift
    {L"Extra ledge", L"Дополнительная полка", L"Қосымша сөре"}, // ExtraLedge
    {L"Collect precipitation", L"Осадки на полке", L"Сөреге жауын-шашын жинау"}, // LedgeOn
    {L"Left offset", L"Отступ слева", L"Сол жақтан ығысу"}, // LeftInset
    {L"Top offset", L"Отступ сверху", L"Жоғарыдан ығысу"}, // TopInset
    {L"Ledge width", L"Ширина полки", L"Сөренің ені"}, // LedgeWidth
    {L"Overlay didn't start. Select Retry.", L"Слой не запущен. Нажми «Повторить».", L"Қабат қосылмады. «Қайталау» түймесін бас."}, // OverlayRetry
    {L"Tray unavailable. Close will minimize the window.", L"Трей недоступен. Крестик свернёт окно.", L"Трей қолжетімсіз. Жабу түймесі терезені жияды."}, // NoTray
    {L"Couldn't read Floevale.ini. Changes last until exit.", L"Floevale.ini не прочитан. Изменения только до выхода.", L"Floevale.ini оқылмады. Өзгерістер шыққанға дейін сақталады."}, // IniCorrupt
    {L"Read-only location. Changes last until exit.", L"Нет доступа на запись. Изменения только до выхода.", L"Жазуға рұқсат жоқ. Өзгерістер шыққанға дейін сақталады."}, // IniLocked
    {L"Saving preferences…", L"Сохраняю настройки…", L"Баптаулар сақталып жатыр…"}, // Saving
    {L"Settings are stored next to the EXE", L"Настройки хранятся рядом с EXE", L"Баптаулар EXE файлының жанында сақталады"}, // LocalIni
    {L"Settings copied from Porosha.ini", L"Настройки из Porosha.ini перенесены", L"Баптаулар Porosha.ini файлынан көшірілді"}, // Imported
    {L"Couldn't read Porosha.ini. Using default settings.", L"Porosha.ini не прочитан. Используются стандартные настройки.", L"Porosha.ini оқылмады. Бастапқы баптаулар қолданылды."}, // ImportInvalid
    {L"Retry", L"Повторить", L"Қайталау"}, // Retry
    {L"Resume", L"Продолжить", L"Жалғастыру"}, // Resume
    {L"Pause", L"Пауза", L"Кідірту"}, // Pause
    {L"Clear", L"Очистить", L"Тазарту"}, // Clear
    {L"Clear drops", L"Убрать капли", L"Тамшыларды тазарту"}, // ClearDrops
    {L"Tray", L"Трей", L"Трей"}, // Tray
    {L"Quit", L"Выйти", L"Шығу"}, // Quit
    {L"Language", L"Язык", L"Тіл"}, // Language
    {L"Open settings", L"Открыть настройки", L"Баптауларды ашу"}, // OpenSettings
    {L"Click to open settings", L"Щелчок: открыть настройки", L"Баптауларды ашу үшін бас"}, // TrayClick
    {L"Match display refresh", L"По частоте экрана", L"Экран жиілігіне сай"}, // MatchRefresh
    {L"Displays", L"Экраны", L"Экрандар"}, // Displays
    {L"Couldn't open the window. Close other instances and try again.", L"Не удалось открыть окно. Закрой другие экземпляры и попробуй снова.", L"Терезе ашылмады. Басқа даналарды жауып, қайта іске қос."}, // StartError
    {L"Not enough memory for the overlay. Try a lower screen resolution.", L"Не хватает памяти для слоя. Попробуй меньшее разрешение экрана.", L"Қабатқа жад жетпейді. Экран ажыратымдылығын азайтып көр."}, // MemoryError
};
static_assert(sizeof(translations)/sizeof(*translations)==static_cast<unsigned>(T::Count));
inline constexpr int lang(int l){return l>=0&&l<=2?l:English;}
inline constexpr const wchar_t* tr(int l,T key){return translations[static_cast<unsigned>(key)][lang(l)];}
inline constexpr const wchar_t* modeTitle(int l,int mode){
    constexpr T labels[]={T::Snow,T::Rain,T::Leaves,T::Blossom};
    return tr(l,labels[bound(mode,0,3)]);
}
} // namespace porosha
