<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="bg_BG">
<context>
    <name>GameAnalysis</name>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="108"/>
        <source>Best</source>
        <translation>Най-добър</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="109"/>
        <source>Excellent</source>
        <translation>Отличен</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="110"/>
        <source>Good</source>
        <translation>Добър</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="111"/>
        <source>Inaccuracy</source>
        <translation>Неточност</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="112"/>
        <source>Mistake</source>
        <translation>Грешка</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="113"/>
        <source>Blunder</source>
        <translation>Груба грешка</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../gui/pgnbook.cpp" line="143"/>
        <location filename="../gui/pgnbook.cpp" line="195"/>
        <source>Cannot open %1</source>
        <translation>Не може да се отвори %1</translation>
    </message>
    <message>
        <location filename="../gui/pgnbook.cpp" line="217"/>
        <source>No games found in file</source>
        <translation>Във файла не са намерени игри</translation>
    </message>
</context>
<context>
    <name>arena::AboutDialog</name>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1284"/>
        <source>About ArenaGUI / Help</source>
        <translation>За ArenaGUI / Помощ</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1297"/>
        <source>&lt;p style=&apos;color:#a9b6c7&apos;&gt;A modern chess GUI in the spirit of the classic Arena. Play, analyse, and run engine tournaments — with a built-in UCI engine.&lt;/p&gt;&lt;p&gt;&lt;b&gt;Built-in engine:&lt;/b&gt; ArenaEngine 2.0 (PVS search, TT, tapered evaluation, MultiPV).&lt;/p&gt;&lt;p style=&apos;color:#7d8a9c&apos;&gt;Qt %1 · C++20 · %2&lt;/p&gt;</source>
        <translation>&lt;p style=&apos;color:#a9b6c7&apos;&gt;Модерен шахматен интерфейс в духа на класическата Arena. Играйте, анализирайте и провеждайте турнири на двигатели — с вграден UCI двигател.&lt;/p&gt;&lt;p&gt;&lt;b&gt;Вграден двигател:&lt;/b&gt; ArenaEngine 2.0 (PVS търсене, TT, стесняваща се оценка, MultiPV).&lt;/p&gt;&lt;p style=&apos;color:#7d8a9c&apos;&gt;Qt %1 · C++20 · %2&lt;/p&gt;</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1310"/>
        <source>&lt;h3&gt;Quick start&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;New game:&lt;/b&gt; &lt;i&gt;Game → New game…&lt;/i&gt; (Ctrl+N) — choose sides (Human/Engine), time control, starting position.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Play vs engine / analysis:&lt;/b&gt; use the Engine menu actions (analyse, hint, play against engine) and engine panels.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Load/Save PGN:&lt;/b&gt; &lt;i&gt;Game → Load PGN…&lt;/i&gt; (Ctrl+Shift+O), &lt;i&gt;Save PGN…&lt;/i&gt; (Ctrl+S). You can also paste FEN (Ctrl+Shift+V) or copy FEN/PGN.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Full game analysis:&lt;/b&gt; &lt;i&gt;Game → Analyze game…&lt;/i&gt; (Ctrl+Shift+A) — evaluates every move, shows accuracy, mistakes and blunders, and can save or apply an annotated PGN.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Crash recovery&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;ArenaGUI autosaves the unfinished game every second — moves, clocks, annotations and engine sides.&lt;/li&gt;&lt;li&gt;If the program or the computer stops unexpectedly, the next start offers to restore the game; choose &lt;b&gt;Restore&lt;/b&gt; or &lt;b&gt;Discard&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;A game closed normally is not kept in the recovery file.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;PGN databases (multiple games)&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;When you load a PGN file with many games, you can pick a game from the list.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Previous/Next game in database:&lt;/b&gt; Ctrl+Left / Ctrl+Right (or Game menu).&lt;/li&gt;&lt;li&gt;&lt;b&gt;GAMES panel&lt;/b&gt; (right side): browse games, click to load. Use the filter box to search by player, event, date, result, round, and &lt;b&gt;Clear&lt;/b&gt; to reset the filter.&lt;/li&gt;&lt;li&gt;The last opened PGN database and selected game are restored on restart.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Board interaction&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Move pieces:&lt;/b&gt; click or drag (when it is your turn).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Right-click drag:&lt;/b&gt; draw arrows and highlight squares on the board.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Shift + Right-click:&lt;/b&gt; board context menu (Flip board, Copy FEN, Copy PGN, Clear drawn arrows/highlights).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Flip board:&lt;/b&gt; Ctrl+F (also available in menus/context menu).&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Keyboard shortcuts&lt;/h3&gt;&lt;table cellpadding=&apos;4&apos;&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+N&lt;/b&gt;&lt;/td&gt;&lt;td&gt;New game&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Z&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Undo&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+F&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Flip board&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Home / End&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Go to first / last move&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Left / Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Previous / next move (in game)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Left / Ctrl+Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Previous / next game in opened PGN database&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+O&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Load PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+S&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Save PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+A&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Analyze the whole game (accuracy, mistakes, annotated PGN)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+C&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Copy FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+V&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Paste FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;F4&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Analyse&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;H&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Hint&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Play engine move / play against engine&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+T&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Tournament&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Toggle sound (if enabled)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Q&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Quit&lt;/td&gt;&lt;/tr&gt;&lt;/table&gt;&lt;h3&gt;Tips&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Use the &lt;b&gt;Engine&lt;/b&gt; menu to manage engines, set opening book (PGN) and depth, and configure Syzygy tablebases.&lt;/li&gt;&lt;li&gt;For tournaments, open &lt;i&gt;Engine → Tournament…&lt;/i&gt; and select at least two engines.&lt;/li&gt;&lt;li&gt;Most actions are also available from the menus and panels — explore the View menu to show/hide panels.&lt;/li&gt;&lt;/ul&gt;</source>
        <translation>&lt;h3&gt;Бърз старт&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Нова игра:&lt;/b&gt; &lt;i&gt;Игра → Нова игра…&lt;/i&gt; (Ctrl+N) — избери страни (Човек/Двигател), контрола за време и начална позиция.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Игра срещу двигател / анализ:&lt;/b&gt; използвай действията в меню Двигател (анализ, подсказка, игра срещу двигател) и панелите на двигателя.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Зареждане/запазване на PGN:&lt;/b&gt; &lt;i&gt;Игра → Зареди PGN…&lt;/i&gt; (Ctrl+Shift+O), &lt;i&gt;Запази PGN…&lt;/i&gt; (Ctrl+S). Можеш също да поставиш FEN (Ctrl+Shift+V) или да копираш FEN/PGN.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Пълен анализ на партията:&lt;/b&gt; &lt;i&gt;Игра → Анализирай партия…&lt;/i&gt; (Ctrl+Shift+A) — оценява всеки ход, показва точност, грешки и груби грешки и може да запази или приложи анотиран PGN.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Възстановяване след срив&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;ArenaGUI автоматично запазва незавършената партия всяка секунда — ходове, часовници, анотации и страни с двигатели.&lt;/li&gt;&lt;li&gt;Ако програмата или компютърът спрат неочаквано, при следващото стартиране ще бъде предложено възстановяване на партията; избери &lt;b&gt;Възстанови&lt;/b&gt; или &lt;b&gt;Отхвърли&lt;/b&gt;.&lt;/li&gt;&lt;li&gt;Нормално затворена партия не се запазва във файла за възстановяване.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;PGN бази (много игри)&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Когато заредиш PGN файл с много игри, можеш да избереш игра от списъка.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Предишна/следваща игра в базата:&lt;/b&gt; Ctrl+Left / Ctrl+Right (или меню Игра).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Панел ИГРИ&lt;/b&gt; (отдясно): разглеждай игрите и щракни за зареждане. Използвай полето за филтър, за да търсиш по играч, събитие, дата, резултат или кръг, и &lt;b&gt;Изчисти&lt;/b&gt;, за да нулираш филтъра.&lt;/li&gt;&lt;li&gt;Последно отворената PGN база и избраната игра се възстановяват при стартиране.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Работа с дъската&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Местене на фигури:&lt;/b&gt; щракни или плъзни (когато е твой ред).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Плъзгане с десен бутон:&lt;/b&gt; рисувай стрелки и маркирай полета върху дъската.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Shift + десен бутон:&lt;/b&gt; контекстно меню на дъската (Обърни дъската, Копирай FEN, Копирай PGN, Изчисти стрелките/маркировките).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Обърни дъската:&lt;/b&gt; Ctrl+F (също в менютата и контекстното меню).&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Клавишни комбинации&lt;/h3&gt;&lt;table cellpadding=&apos;4&apos;&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+N&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Нова игра&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Z&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Отмяна&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+F&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Обърни дъската&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Home / End&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Първи / последен ход&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Left / Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Предишен / следващ ход (в играта)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Left / Ctrl+Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Предишна / следваща игра в отворената PGN база&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+O&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Зареди PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+S&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Запази PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+A&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Пълен анализ на партията (точност, грешки, анотиран PGN)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+C&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Копирай FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+V&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Постави FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;F4&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Анализ&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;H&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Подсказка&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Ход на двигателя / игра срещу двигател&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+T&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Турнир&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Включи/изключи звука (ако е разрешен)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Q&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Изход&lt;/td&gt;&lt;/tr&gt;&lt;/table&gt;&lt;h3&gt;Съвети&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Използвай меню &lt;b&gt;Двигател&lt;/b&gt;, за да управляваш двигателите, да зададеш дебютна книга (PGN) и дълбочина, както и Syzygy таблици.&lt;/li&gt;&lt;li&gt;За турнири отвори &lt;i&gt;Двигател → Турнир…&lt;/i&gt; и избери поне два двигателя.&lt;/li&gt;&lt;li&gt;Повечето действия са достъпни и от менютата и панелите — разгледай меню Изглед, за да показваш/скриваш панели.&lt;/li&gt;&lt;/ul&gt;</translation>
    </message>
    <message>
        <source>&lt;h3&gt;Quick start&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;New game:&lt;/b&gt; &lt;i&gt;Game → New game…&lt;/i&gt; (Ctrl+N) — choose sides (Human/Engine), time control, starting position.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Play vs engine / analysis:&lt;/b&gt; use the Engine menu actions (analyse, hint, play against engine) and engine panels.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Load/Save PGN:&lt;/b&gt; &lt;i&gt;Game → Load PGN…&lt;/i&gt; (Ctrl+Shift+O), &lt;i&gt;Save PGN…&lt;/i&gt; (Ctrl+S). You can also paste FEN (Ctrl+Shift+V) or copy FEN/PGN.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Full game analysis:&lt;/b&gt; &lt;i&gt;Game → Analyze game…&lt;/i&gt; (Ctrl+Shift+A) — evaluates every move, shows accuracy, mistakes and blunders, and can save or apply an annotated PGN.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;PGN databases (multiple games)&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;When you load a PGN file with many games, you can pick a game from the list.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Previous/Next game in database:&lt;/b&gt; Ctrl+Left / Ctrl+Right (or Game menu).&lt;/li&gt;&lt;li&gt;&lt;b&gt;GAMES panel&lt;/b&gt; (right side): browse games, click to load. Use the filter box to search by player, event, date, result, round, and &lt;b&gt;Clear&lt;/b&gt; to reset the filter.&lt;/li&gt;&lt;li&gt;The last opened PGN database and selected game are restored on restart.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Board interaction&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Move pieces:&lt;/b&gt; click or drag (when it is your turn).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Right-click drag:&lt;/b&gt; draw arrows and highlight squares on the board.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Shift + Right-click:&lt;/b&gt; board context menu (Flip board, Copy FEN, Copy PGN, Clear drawn arrows/highlights).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Flip board:&lt;/b&gt; Ctrl+F (also available in menus/context menu).&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Keyboard shortcuts&lt;/h3&gt;&lt;table cellpadding=&apos;4&apos;&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+N&lt;/b&gt;&lt;/td&gt;&lt;td&gt;New game&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Z&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Undo&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+F&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Flip board&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Home / End&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Go to first / last move&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Left / Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Previous / next move (in game)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Left / Ctrl+Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Previous / next game in opened PGN database&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+O&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Load PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+S&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Save PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+A&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Analyze the whole game (accuracy, mistakes, annotated PGN)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+C&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Copy FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+V&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Paste FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;F4&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Analyse&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;H&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Hint&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Play engine move / play against engine&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+T&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Tournament&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Toggle sound (if enabled)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Q&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Quit&lt;/td&gt;&lt;/tr&gt;&lt;/table&gt;&lt;h3&gt;Tips&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Use the &lt;b&gt;Engine&lt;/b&gt; menu to manage engines, set opening book (PGN) and depth, and configure Syzygy tablebases.&lt;/li&gt;&lt;li&gt;For tournaments, open &lt;i&gt;Engine → Tournament…&lt;/i&gt; and select at least two engines.&lt;/li&gt;&lt;li&gt;Most actions are also available from the menus and panels — explore the View menu to show/hide panels.&lt;/li&gt;&lt;/ul&gt;</source>
        <translation type="vanished">&lt;h3&gt;Бърз старт&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Нова игра:&lt;/b&gt; &lt;i&gt;Игра → Нова игра…&lt;/i&gt; (Ctrl+N) — избери страни (Човек/Двигател), контрола за време и начална позиция.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Игра срещу двигател / анализ:&lt;/b&gt; използвай действията в меню Двигател (анализ, подсказка, игра срещу двигател) и панелите на двигателя.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Зареждане/запазване на PGN:&lt;/b&gt; &lt;i&gt;Игра → Зареди PGN…&lt;/i&gt; (Ctrl+Shift+O), &lt;i&gt;Запази PGN…&lt;/i&gt; (Ctrl+S). Можеш също да поставиш FEN (Ctrl+Shift+V) или да копираш FEN/PGN.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Пълен анализ на партията:&lt;/b&gt; &lt;i&gt;Игра → Анализирай партия…&lt;/i&gt; (Ctrl+Shift+A) — оценява всеки ход, показва точност, грешки и груби грешки и може да запази или приложи анотиран PGN.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;PGN бази (много игри)&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Когато заредиш PGN файл с много игри, можеш да избереш игра от списъка.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Предишна/следваща игра в базата:&lt;/b&gt; Ctrl+Left / Ctrl+Right (или меню Игра).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Панел ИГРИ&lt;/b&gt; (отдясно): разглеждай игрите и щракни за зареждане. Използвай полето за филтър, за да търсиш по играч, събитие, дата, резултат или кръг, и &lt;b&gt;Изчисти&lt;/b&gt;, за да нулираш филтъра.&lt;/li&gt;&lt;li&gt;Последно отворената PGN база и избраната игра се възстановяват при стартиране.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Работа с дъската&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Местене на фигури:&lt;/b&gt; щракни или плъзни (когато е твой ред).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Плъзгане с десен бутон:&lt;/b&gt; рисувай стрелки и маркирай полета върху дъската.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Shift + десен бутон:&lt;/b&gt; контекстно меню на дъската (Обърни дъската, Копирай FEN, Копирай PGN, Изчисти стрелките/маркировките).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Обърни дъската:&lt;/b&gt; Ctrl+F (също в менютата и контекстното меню).&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Клавишни комбинации&lt;/h3&gt;&lt;table cellpadding=&apos;4&apos;&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+N&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Нова игра&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Z&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Отмяна&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+F&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Обърни дъската&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Home / End&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Първи / последен ход&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Left / Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Предишен / следващ ход (в играта)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Left / Ctrl+Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Предишна / следваща игра в отворената PGN база&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+O&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Зареди PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+S&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Запази PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+A&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Пълен анализ на партията (точност, грешки, анотиран PGN)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+C&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Копирай FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+V&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Постави FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;F4&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Анализ&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;H&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Подсказка&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Ход на двигателя / игра срещу двигател&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+T&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Турнир&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Включи/изключи звука (ако е разрешен)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Q&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Изход&lt;/td&gt;&lt;/tr&gt;&lt;/table&gt;&lt;h3&gt;Съвети&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Използвай меню &lt;b&gt;Двигател&lt;/b&gt;, за да управляваш двигателите, да зададеш дебютна книга (PGN) и дълбочина, както и Syzygy таблици.&lt;/li&gt;&lt;li&gt;За турнири отвори &lt;i&gt;Двигател → Турнир…&lt;/i&gt; и избери поне два двигателя.&lt;/li&gt;&lt;li&gt;Повечето действия са достъпни и от менютата и панелите — разгледай меню Изглед, за да показваш/скриваш панели.&lt;/li&gt;&lt;/ul&gt;</translation>
    </message>
    <message>
        <source>&lt;h3&gt;Quick start&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;New game:&lt;/b&gt; &lt;i&gt;Game → New game…&lt;/i&gt; (Ctrl+N) — choose sides (Human/Engine), time control, starting position.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Play vs engine / analysis:&lt;/b&gt; use the Engine menu actions (analyse, hint, play against engine) and engine panels.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Load/Save PGN:&lt;/b&gt; &lt;i&gt;Game → Load PGN…&lt;/i&gt; (Ctrl+Shift+O), &lt;i&gt;Save PGN…&lt;/i&gt; (Ctrl+S). You can also paste FEN (Ctrl+Shift+V) or copy FEN/PGN.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;PGN databases (multiple games)&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;When you load a PGN file with many games, you can pick a game from the list.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Previous/Next game in database:&lt;/b&gt; Ctrl+Left / Ctrl+Right (or Game menu).&lt;/li&gt;&lt;li&gt;&lt;b&gt;GAMES panel&lt;/b&gt; (right side): browse games, click to load. Use the filter box to search by player, event, date, result, round, and &lt;b&gt;Clear&lt;/b&gt; to reset the filter.&lt;/li&gt;&lt;li&gt;The last opened PGN database and selected game are restored on restart.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Board interaction&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Move pieces:&lt;/b&gt; click or drag (when it is your turn).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Right-click drag:&lt;/b&gt; draw arrows and highlight squares on the board.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Shift + Right-click:&lt;/b&gt; board context menu (Flip board, Copy FEN, Copy PGN, Clear drawn arrows/highlights).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Flip board:&lt;/b&gt; Ctrl+F (also available in menus/context menu).&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Keyboard shortcuts&lt;/h3&gt;&lt;table cellpadding=&apos;4&apos;&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+N&lt;/b&gt;&lt;/td&gt;&lt;td&gt;New game&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Z&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Undo&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+F&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Flip board&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Home / End&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Go to first / last move&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Left / Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Previous / next move (in game)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Left / Ctrl+Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Previous / next game in opened PGN database&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+O&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Load PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+S&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Save PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+C&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Copy FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+V&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Paste FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;F4&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Analyse&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;H&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Hint&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Play engine move / play against engine&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+T&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Tournament&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Toggle sound (if enabled)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Q&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Quit&lt;/td&gt;&lt;/tr&gt;&lt;/table&gt;&lt;h3&gt;Tips&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Use the &lt;b&gt;Engine&lt;/b&gt; menu to manage engines, set opening book (PGN) and depth, and configure Syzygy tablebases.&lt;/li&gt;&lt;li&gt;For tournaments, open &lt;i&gt;Engine → Tournament…&lt;/i&gt; and select at least two engines.&lt;/li&gt;&lt;li&gt;Most actions are also available from the menus and panels — explore the View menu to show/hide panels.&lt;/li&gt;&lt;/ul&gt;</source>
        <translation type="vanished">&lt;h3&gt;Бърз старт&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Нова игра:&lt;/b&gt; &lt;i&gt;Игра → Нова игра…&lt;/i&gt; (Ctrl+N) — избери страни (Човек/Двигател), контрола за време и начална позиция.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Игра срещу двигател / анализ:&lt;/b&gt; използвай действията в меню Двигател (анализ, подсказка, игра срещу двигател) и панелите на двигателя.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Зареждане/запазване на PGN:&lt;/b&gt; &lt;i&gt;Игра → Зареди PGN…&lt;/i&gt; (Ctrl+Shift+O), &lt;i&gt;Запази PGN…&lt;/i&gt; (Ctrl+S). Можеш също да поставиш FEN (Ctrl+Shift+V) или да копираш FEN/PGN.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;PGN бази (много игри)&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Когато заредиш PGN файл с много игри, можеш да избереш игра от списъка.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Предишна/следваща игра в базата:&lt;/b&gt; Ctrl+Left / Ctrl+Right (или меню Игра).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Панел ИГРИ&lt;/b&gt; (отдясно): разглеждай игрите и щракни за зареждане. Използвай полето за филтър, за да търсиш по играч, събитие, дата, резултат или кръг, и &lt;b&gt;Изчисти&lt;/b&gt;, за да нулираш филтъра.&lt;/li&gt;&lt;li&gt;Последно отворената PGN база и избраната игра се възстановяват при стартиране.&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Работа с дъската&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;&lt;b&gt;Местене на фигури:&lt;/b&gt; щракни или плъзни (когато е твой ред).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Плъзгане с десен бутон:&lt;/b&gt; рисувай стрелки и маркирай полета върху дъската.&lt;/li&gt;&lt;li&gt;&lt;b&gt;Shift + десен бутон:&lt;/b&gt; контекстно меню на дъската (Обърни дъската, Копирай FEN, Копирай PGN, Изчисти стрелките/маркировките).&lt;/li&gt;&lt;li&gt;&lt;b&gt;Обърни дъската:&lt;/b&gt; Ctrl+F (също в менютата и контекстното меню).&lt;/li&gt;&lt;/ul&gt;&lt;h3&gt;Клавишни комбинации&lt;/h3&gt;&lt;table cellpadding=&apos;4&apos;&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+N&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Нова игра&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Z&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Отмяна&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+F&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Обърни дъската&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Home / End&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Първи / последен ход&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Left / Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Предишен / следващ ход (в играта)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Left / Ctrl+Right&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Предишна / следваща игра в отворената PGN база&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+O&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Зареди PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+S&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Запази PGN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+C&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Копирай FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+V&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Постави FEN&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;F4&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Анализ&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;H&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Подсказка&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Shift+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Ход на двигателя / игра срещу двигател&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+T&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Турнир&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+M&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Включи/изключи звука (ако е разрешен)&lt;/td&gt;&lt;/tr&gt;&lt;tr&gt;&lt;td&gt;&lt;b&gt;Ctrl+Q&lt;/b&gt;&lt;/td&gt;&lt;td&gt;Изход&lt;/td&gt;&lt;/tr&gt;&lt;/table&gt;&lt;h3&gt;Съвети&lt;/h3&gt;&lt;ul&gt;&lt;li&gt;Използвай меню &lt;b&gt;Двигател&lt;/b&gt;, за да управляваш двигателите, да зададеш дебютна книга (PGN) и дълбочина, както и Syzygy таблици.&lt;/li&gt;&lt;li&gt;За турнири отвори &lt;i&gt;Двигател → Турнир…&lt;/i&gt; и избери поне два двигателя.&lt;/li&gt;&lt;li&gt;Повечето действия са достъпни и от менютата и панелите — разгледай меню Изглед, за да показваш/скриваш панели.&lt;/li&gt;&lt;/ul&gt;</translation>
    </message>
</context>
<context>
    <name>arena::AnalysisPanel</name>
    <message>
        <location filename="../gui/panels.cpp" line="296"/>
        <location filename="../gui/panels.cpp" line="496"/>
        <source>Analysis idle</source>
        <translation>Анализът е спрян</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="302"/>
        <source>Eval</source>
        <translation>Оценка</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="302"/>
        <source>Depth</source>
        <translation>Дълбочина</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="302"/>
        <source>Best line</source>
        <translation>Най-добра линия</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="321"/>
        <source>UCI output of the engines is shown here.</source>
        <translation>Тук се показва UCI изходът на двигателите.</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="337"/>
        <source>POSITION</source>
        <translation>ПОЗИЦИЯ</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="371"/>
        <source>Turn</source>
        <translation>Ход</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="372"/>
        <source>Material</source>
        <translation>Материал</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="373"/>
        <source>Legal moves</source>
        <translation>Легални ходове</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="374"/>
        <source>Castling</source>
        <translation>Рокада</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="375"/>
        <source>En passant</source>
        <translation>Ан пасан</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="376"/>
        <source>Phase</source>
        <translation>Фаза</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="380"/>
        <source>Copy</source>
        <translation>Копирай</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="381"/>
        <source>Copy the FEN of this position</source>
        <translation>Копирай FEN на тази позиция</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="385"/>
        <source>FEN</source>
        <translation>FEN</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="407"/>
        <source>W %1</source>
        <translation>Б %1</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="408"/>
        <source>B %1</source>
        <translation>Ч %1</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="439"/>
        <source>%1 to move · move %2%3</source>
        <translation>%1 на ход · ход %2%3</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="440"/>
        <source>White</source>
        <translation>Бели</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="440"/>
        <source>Black</source>
        <translation>Черни</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="441"/>
        <source> · check!</source>
        <translation> · шах!</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="462"/>
        <source>none</source>
        <translation>няма</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="472"/>
        <source>Endgame</source>
        <translation>Ендшпил</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="473"/>
        <source>Opening</source>
        <translation>Дебют</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="474"/>
        <source>Middlegame</source>
        <translation>Миттелшпил</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="492"/>
        <source>Analysing with %1 · MultiPV %2</source>
        <translation>Анализ с %1 · MultiPV %2</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="555"/>
        <source>depth %1 · %2 nodes · %3 kn/s</source>
        <translation>дълбочина %1 · %2 възела · %3 kn/s</translation>
    </message>
</context>
<context>
    <name>arena::ClockWidget</name>
    <message>
        <location filename="../gui/panels.cpp" line="47"/>
        <source>Player</source>
        <translation>Играч</translation>
    </message>
</context>
<context>
    <name>arena::EngineManagerDialog</name>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="67"/>
        <source>Engine Manager</source>
        <translation>Мениджър на двигатели</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="74"/>
        <source>Add engine…</source>
        <translation>Добави двигател…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="75"/>
        <source>Remove</source>
        <translation>Премахни</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="80"/>
        <source>Installed engines</source>
        <translation>Инсталирани двигатели</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="88"/>
        <source>Browse…</source>
        <translation>Търси…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="101"/>
        <source>Allow engine&apos;s own opening book</source>
        <translation>Разреши собствената дебютна книга на двигателя</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="102"/>
        <source>Ponder (think on opponent&apos;s time)</source>
        <translation>Пондър (мислене по време на хода на противника)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="110"/>
        <source>Name</source>
        <translation>Име</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="111"/>
        <source>Executable</source>
        <translation>Изпълним файл</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="112"/>
        <source>Arguments</source>
        <translation>Аргументи</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="113"/>
        <source>Working directory</source>
        <translation>Работна папка</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="114"/>
        <source>Hash</source>
        <translation>Хеш</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="115"/>
        <source>Threads</source>
        <translation>Нишки</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="116"/>
        <source>Skill level</source>
        <translation>Ниво на умение</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="120"/>
        <source>Engine options (UCI)</source>
        <translation>Опции на двигателя (UCI)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="123"/>
        <source>Option</source>
        <translation>Опция</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="123"/>
        <source>Value</source>
        <translation>Стойност</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="134"/>
        <source>Read from engine</source>
        <translation>Прочети от двигателя</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="135"/>
        <source>Read the engine&apos;s option list, then edit the values you need.</source>
        <translation>Прочети списъка с опции на двигателя, после редактирай нужните стойности.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="146"/>
        <source>Save changes</source>
        <translation>Запази промените</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="147"/>
        <source>Test UCI handshake</source>
        <translation>Тествай UCI връзката</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="148"/>
        <source>Close</source>
        <translation>Затвори</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="261"/>
        <source>type: %1</source>
        <translation>тип: %1</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="325"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="407"/>
        <source>Choose an executable first.</source>
        <translation>Първо избери изпълним файл.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="329"/>
        <source>Reading UCI options…</source>
        <translation>Четене на UCI опциите…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="342"/>
        <source>This engine reports no additional options.</source>
        <translation>Този двигател не съобщава допълнителни опции.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="343"/>
        <source>%1 options read from the engine.</source>
        <translation>Прочетени %1 опции от двигателя.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="356"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="441"/>
        <source>Engine failed to start.</source>
        <translation>Двигателят не успя да стартира.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="369"/>
        <source>Saved.</source>
        <translation>Запазено.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="374"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="400"/>
        <source>New engine</source>
        <translation>Нов двигател</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="396"/>
        <source>Select engine executable</source>
        <translation>Избери изпълним файл на двигател</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="397"/>
        <source>Executables (*.exe *.bat *.cmd);;All files (*)</source>
        <translation>Изпълними файлове (*.exe *.bat *.cmd);;Всички файлове (*)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="410"/>
        <source>Testing…</source>
        <translation>Тестване…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="411"/>
        <source>--- UCI handshake: --&gt; = sent by ArenaGUI, &lt;-- = engine reply</source>
        <translation>--- UCI връзка: --&gt; = изпратено от ArenaGUI, &lt;-- = отговор на двигателя</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="412"/>
        <source>--- &quot;default ...&quot; is the engine&apos;s factory default, not your setting</source>
        <translation>--- „default ...“ е фабричната стойност на двигателя, не твоята настройка</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="423"/>
        <source>Ponder %1</source>
        <translation>Пондър %1</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="423"/>
        <source>on</source>
        <translation>вкл.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="423"/>
        <source>off</source>
        <translation>изкл.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="424"/>
        <source>OwnBook off</source>
        <translation>OwnBook изкл.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="425"/>
        <source>--- handshake OK: %1 UCI options; ArenaGUI values: %2 ---</source>
        <translation>--- връзката е OK: %1 UCI опции; стойности на ArenaGUI: %2 ---</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="427"/>
        <source>Handshake OK — %1 options. ArenaGUI sends: %2.</source>
        <translation>Връзката е OK — %1 опции. ArenaGUI изпраща: %2.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="436"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="442"/>
        <source>--- %1 ---</source>
        <translation>--- %1 ---</translation>
    </message>
</context>
<context>
    <name>arena::EngineStatsWidget</name>
    <message>
        <location filename="../gui/panels.cpp" line="899"/>
        <source>EVAL</source>
        <translation>ОЦЕНКА</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="899"/>
        <source>MATERIAL</source>
        <translation>МАТЕРИАЛ</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="899"/>
        <source>MOVE</source>
        <translation>ХОД</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="899"/>
        <source>DEPTH</source>
        <translation>ДЪЛБОЧИНА</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="899"/>
        <source>NODES</source>
        <translation>ВЪЗЛИ</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="899"/>
        <source>SPEED</source>
        <translation>СКОРОСТ</translation>
    </message>
</context>
<context>
    <name>arena::EngineWorker</name>
    <message>
        <location filename="../gui/engineworker.cpp" line="18"/>
        <source>Engine &quot;%1&quot; did not answer the UCI handshake.</source>
        <translation>Двигателят „%1“ не отговори на UCI връзката.</translation>
    </message>
    <message>
        <location filename="../gui/engineworker.cpp" line="30"/>
        <source>Could not start &quot;%1&quot;. Check the engine path.</source>
        <translation>Не може да се стартира „%1“. Провери пътя до двигателя.</translation>
    </message>
    <message>
        <location filename="../gui/engineworker.cpp" line="52"/>
        <source>No engine executable configured.</source>
        <translation>Не е зададен изпълним файл на двигател.</translation>
    </message>
    <message>
        <location filename="../gui/engineworker.cpp" line="57"/>
        <source>Engine executable not found:
%1</source>
        <translation>Изпълнимият файл на двигателя не е намерен:
%1</translation>
    </message>
    <message>
        <location filename="../gui/engineworker.cpp" line="72"/>
        <source>Engine failed to start:
%1</source>
        <translation>Двигателят не успя да стартира:
%1</translation>
    </message>
    <message>
        <location filename="../gui/engineworker.cpp" line="221"/>
        <source>Engine &quot;%1&quot; crashed.</source>
        <translation>Двигателят „%1“ се срина.</translation>
    </message>
    <message>
        <location filename="../gui/engineworker.cpp" line="222"/>
        <source>Engine &quot;%1&quot; exited (code %2).</source>
        <translation>Двигателят „%1“ приключи (код %2).</translation>
    </message>
</context>
<context>
    <name>arena::EpdTestDialog</name>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1420"/>
        <source>EPD Test Suite</source>
        <translation>EPD тестове</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1425"/>
        <source>EPD file…</source>
        <translation>EPD файл…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1426"/>
        <source>Browse…</source>
        <translation>Търси…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1432"/>
        <source> ms</source>
        <translation> мс</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1433"/>
        <source>Start</source>
        <translation>Старт</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1435"/>
        <source>Stop</source>
        <translation>Стоп</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1437"/>
        <source>EPD:</source>
        <translation>EPD:</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1440"/>
        <source>Engine:</source>
        <translation>Двигател:</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1442"/>
        <source>Time:</source>
        <translation>Време:</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1449"/>
        <source>Load an EPD file and press Start.</source>
        <translation>Зареди EPD файл и натисни Старт.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1481"/>
        <source>Done: %1/%2 passed, %3 failed, %4 ms total</source>
        <translation>Готово: успешни %1/%2, неуспешни %3, общо %4 мс</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1482"/>
        <source>Done: %1 passed, %2 failed</source>
        <translation>Готово: успешни %1, неуспешни %2</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1488"/>
        <source>Test %1/%2: %3</source>
        <translation>Тест %1/%2: %3</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1489"/>
        <source>No engine.</source>
        <translation>Няма двигател.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1496"/>
        <source>Open EPD</source>
        <translation>Отвори EPD</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1496"/>
        <source>EPD (*.epd);;All (*)</source>
        <translation>EPD (*.epd);;Всички (*)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1503"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1511"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1512"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1515"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1562"/>
        <source>EPD</source>
        <translation>EPD</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1503"/>
        <source>Cannot open file.</source>
        <translation>Файлът не може да се отвори.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1511"/>
        <source>No valid EPD tests found.</source>
        <translation>Не са намерени валидни EPD тестове.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1512"/>
        <source>No engine configured.</source>
        <translation>Не е конфигуриран двигател.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1515"/>
        <source>Engine not found.</source>
        <translation>Двигателят не е намерен.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1520"/>
        <source>Running %1 tests with %2 (%3 ms)…</source>
        <translation>Стартирани EPD тестове: %1 · двигател: %2 · %3 мс…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1523"/>
        <source>Engine died: %1</source>
        <translation>Двигателят приключи: %1</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1550"/>
        <source>expected one of: %1</source>
        <translation>очакван един от: %1</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1551"/>
        <source>played avoid-move %1</source>
        <translation>изигра забранен ход %1</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1552"/>
        <source>invalid FEN</source>
        <translation>невалиден FEN</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1555"/>
        <source>[OK]   %1  best=%2  (%3 ms)</source>
        <translation>[OK]   %1  най-добър=%2  (%3 мс)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1556"/>
        <source>[FAIL] %1  best=%2  — %3 (%4 ms)</source>
        <translation>[FAIL] %1  най-добър=%2  — %3 (%4 мс)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1562"/>
        <source>Failed to start engine: %1</source>
        <translation>Двигателят не успя да стартира: %1</translation>
    </message>
</context>
<context>
    <name>arena::EvalGraphWidget</name>
    <message>
        <location filename="../gui/panels.cpp" line="697"/>
        <source>waiting for evaluation</source>
        <translation>изчакване на оценка</translation>
    </message>
</context>
<context>
    <name>arena::Game</name>
    <message>
        <location filename="../gui/game.cpp" line="282"/>
        <source>Insufficient material</source>
        <translation>Недостатъчен материал</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="283"/>
        <source>Fifty-move rule</source>
        <translation>Правило за 50 хода</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="284"/>
        <source>Threefold repetition</source>
        <translation>Трикратно повторение</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="286"/>
        <source>Checkmate</source>
        <translation>Мат</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="287"/>
        <source>Stalemate</source>
        <translation>Пат</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="302"/>
        <source>%1 resigned</source>
        <translation>%1 се предаде</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="302"/>
        <source>White</source>
        <translation>Бели</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="302"/>
        <source>Black</source>
        <translation>Черни</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="427"/>
        <source>Invalid FEN string.</source>
        <translation>Невалиден FEN низ.</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="613"/>
        <source>Could not parse move &quot;%1&quot;.</source>
        <translation>Не може да се разчете ходът „%1“.</translation>
    </message>
    <message>
        <location filename="../gui/game.cpp" line="617"/>
        <source>Result from PGN</source>
        <translation>Резултат от PGN</translation>
    </message>
</context>
<context>
    <name>arena::GameAnalysisDialog</name>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="479"/>
        <location filename="../gui/gameanalysis.cpp" line="598"/>
        <location filename="../gui/gameanalysis.cpp" line="603"/>
        <location filename="../gui/gameanalysis.cpp" line="632"/>
        <location filename="../gui/gameanalysis.cpp" line="658"/>
        <location filename="../gui/gameanalysis.cpp" line="790"/>
        <location filename="../gui/gameanalysis.cpp" line="800"/>
        <source>Game analysis</source>
        <translation>Анализ на партия</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="486"/>
        <source>Analysis settings</source>
        <translation>Настройки на анализа</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="498"/>
        <source>Depth</source>
        <translation>Дълбочина</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="499"/>
        <source>Time per move</source>
        <translation>Време за ход</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="509"/>
        <source> ms</source>
        <translation> мс</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="512"/>
        <source>Analyze</source>
        <translation>Анализирай</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="514"/>
        <source>Stop</source>
        <translation>Спри</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="517"/>
        <source>Engine:</source>
        <translation>Двигател:</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="520"/>
        <source>Limit:</source>
        <translation>Ограничение:</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="532"/>
        <source>%v / %m positions</source>
        <translation>%v / %m позиции</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="534"/>
        <source>Choose the engine and press Analyze.</source>
        <translation>Изберете двигател и натиснете „Анализирай“.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="538"/>
        <source>Summary</source>
        <translation>Обобщение</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="540"/>
        <source>No analysis yet.</source>
        <translation>Все още няма анализ.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="548"/>
        <source>#</source>
        <translation>№</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="548"/>
        <source>Move</source>
        <translation>Ход</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="548"/>
        <source>Eval</source>
        <translation>Оценка</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="548"/>
        <source>Best</source>
        <translation>Най-добър</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="549"/>
        <source>Loss</source>
        <translation>Загуба</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="549"/>
        <source>Verdict</source>
        <translation>Качество</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="570"/>
        <source>Copy annotated PGN</source>
        <translation>Копирай анотирания PGN</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="571"/>
        <source>Save annotated PGN…</source>
        <translation>Запази анотирания PGN…</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="572"/>
        <source>Apply to game</source>
        <translation>Приложи към партията</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="598"/>
        <source>No engine is configured.</source>
        <translation>Не е конфигуриран двигател.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="603"/>
        <source>The selected engine was not found.</source>
        <translation>Избраният двигател не е намерен.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="618"/>
        <source>Analyzing…</source>
        <translation>Анализиране…</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="621"/>
        <source>Starting the engine…</source>
        <translation>Стартиране на двигателя…</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="631"/>
        <location filename="../gui/gameanalysis.cpp" line="656"/>
        <source>Analysis failed.</source>
        <translation>Анализът е неуспешен.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="648"/>
        <source>Analysis complete: %1 moves.</source>
        <translation>Анализът завърши: %1 хода.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="664"/>
        <location filename="../gui/gameanalysis.cpp" line="666"/>
        <source>Analysis stopped.</source>
        <translation>Анализът е спрян.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="675"/>
        <source>Analyzed %1 of %2 positions…</source>
        <translation>Анализирани %1 от %2 позиции…</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="727"/>
        <source>Eval %1, loss %2 cp, best %3</source>
        <translation>Оценка %1, загуба %2 cp, най-добър %3</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="745"/>
        <source>&lt;b&gt;Accuracy:&lt;/b&gt; White %1% · Black %2%</source>
        <translation>&lt;b&gt;Точност:&lt;/b&gt; бели %1% · черни %2%</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="748"/>
        <source>&lt;b&gt;Average loss:&lt;/b&gt; %1 cp · %2 cp</source>
        <translation>&lt;b&gt;Средна загуба:&lt;/b&gt; %1 cp · %2 cp</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="751"/>
        <source>&lt;b&gt;Inaccuracies:&lt;/b&gt; %1 · %2 &amp;nbsp;&amp;nbsp; &lt;b&gt;Mistakes:&lt;/b&gt; %3 · %4 &amp;nbsp;&amp;nbsp; &lt;b&gt;Blunders:&lt;/b&gt; %5 · %6</source>
        <translation>&lt;b&gt;Неточности:&lt;/b&gt; %1 · %2 &amp;nbsp;&amp;nbsp; &lt;b&gt;Грешки:&lt;/b&gt; %3 · %4 &amp;nbsp;&amp;nbsp; &lt;b&gt;Груби грешки:&lt;/b&gt; %5 · %6</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="779"/>
        <source>Annotated PGN copied to the clipboard.</source>
        <translation>Анотираният PGN е копиран в клипборда.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="784"/>
        <source>Save annotated PGN</source>
        <translation>Запази анотиран PGN</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="786"/>
        <source>PGN (*.pgn);;All (*)</source>
        <translation>PGN (*.pgn);;Всички файлове (*)</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="790"/>
        <source>Cannot write %1</source>
        <translation>Не може да се запише %1</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="795"/>
        <source>Annotated PGN saved to %1</source>
        <translation>Анотираният PGN е записан в %1</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="801"/>
        <source>The analysis is still running. Stop it and close?</source>
        <translation>Анализът все още тече. Да се спре ли и да се затвори?</translation>
    </message>
</context>
<context>
    <name>arena::GameAnalyzer</name>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="136"/>
        <source>Analysis is already running.</source>
        <translation>Анализът вече тече.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="140"/>
        <source>No engine executable configured.</source>
        <translation>Не е зададен изпълним файл на двигател.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="146"/>
        <source>Cannot parse the game.</source>
        <translation>Партията не може да бъде разчетена.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="150"/>
        <source>The game has no moves to analyze.</source>
        <translation>Партията няма ходове за анализ.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="170"/>
        <source>The starting position is invalid.</source>
        <translation>Началната позиция е невалидна.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="181"/>
        <source>The game contains an invalid move.</source>
        <translation>Партията съдържа невалиден ход.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="267"/>
        <source>The analysis engine is not ready.</source>
        <translation>Двигателят за анализ не е готов.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="286"/>
        <source>The engine returned no move for the current position.</source>
        <translation>Двигателят не върна ход за текущата позиция.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="290"/>
        <source>The engine did not return an evaluation for the current position.</source>
        <translation>Двигателят не върна оценка за текущата позиция.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="326"/>
        <source>The engine stopped responding during the analysis.</source>
        <translation>Двигателят спря да отговаря по време на анализа.</translation>
    </message>
    <message>
        <location filename="../gui/gameanalysis.cpp" line="392"/>
        <source>loss %1 cp</source>
        <translation>загуба %1 cp</translation>
    </message>
</context>
<context>
    <name>arena::LivePgnDialog</name>
    <message>
        <location filename="../gui/livepgn.cpp" line="27"/>
        <source>Live PGN</source>
        <translation>PGN на живо</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="31"/>
        <source>The current game is written to this file after every move, so another chess program or a broadcast tool can follow it live.</source>
        <translation>Текущата игра се записва във файла след всеки ход, така че друга шахматна програма или инструмент за предаване може да я следи на живо.</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="39"/>
        <source>Live PGN is disabled for this tournament.</source>
        <translation>PGN на живо е изключен за този турнир.</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="40"/>
        <source>File: %1</source>
        <translation>Файл: %1</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="51"/>
        <location filename="../gui/livepgn.cpp" line="115"/>
        <source>Waiting for the first move…</source>
        <translation>Изчакване на първия ход…</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="59"/>
        <source>Copy PGN</source>
        <translation>Копирай PGN</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="60"/>
        <source>Save as…</source>
        <translation>Запази като…</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="61"/>
        <source>Open folder</source>
        <translation>Отвори папката</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="74"/>
        <source>Copied to the clipboard.</source>
        <translation>Копирано в клипборда.</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="78"/>
        <location filename="../gui/livepgn.cpp" line="83"/>
        <location filename="../gui/livepgn.cpp" line="89"/>
        <source>Save live PGN</source>
        <translation>Запази PGN на живо</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="79"/>
        <source>PGN files (*.pgn);;All files (*)</source>
        <translation>PGN файлове (*.pgn);;Всички файлове (*)</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="92"/>
        <source>Saved to %1</source>
        <translation>Запазено в %1</translation>
    </message>
    <message>
        <location filename="../gui/livepgn.cpp" line="118"/>
        <source>Updated %1</source>
        <translation>Обновено %1</translation>
    </message>
</context>
<context>
    <name>arena::MainWindow</name>
    <message>
        <location filename="../gui/mainwindow.cpp" line="127"/>
        <source>ArenaGUI %1 - Chess Arena</source>
        <translation>ArenaGUI %1 - Шахматна арена</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="164"/>
        <source>White ran out of time</source>
        <translation>Белите изпуснаха времето</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="165"/>
        <source>Black ran out of time</source>
        <translation>Черните изпуснаха времето</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="173"/>
        <source>1-0 · %1</source>
        <translation>1-0 · %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="174"/>
        <source>0-1 · %1</source>
        <translation>0-1 · %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="175"/>
        <source>½-½ · %1</source>
        <translation>½-½ · %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="185"/>
        <source>Ready — press New Game (Ctrl+N) to start.</source>
        <translation>Готово — натисни Нова игра (Ctrl+N), за да започнеш.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="238"/>
        <location filename="../gui/mainwindow.cpp" line="2532"/>
        <location filename="../gui/mainwindow.cpp" line="2981"/>
        <source>Black</source>
        <translation>Черни</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="241"/>
        <source>0.00</source>
        <translation>0.00</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="251"/>
        <source>Wheel: zoom board · Middle-drag: pan when zoomed in · Middle double-click: reset view</source>
        <translation>Колело: мащаб на дъската · Среден бутон с влачене: местене при увеличение · Среден бутон двойно щракване: нулиране на изгледа</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="257"/>
        <location filename="../gui/mainwindow.cpp" line="2531"/>
        <location filename="../gui/mainwindow.cpp" line="2981"/>
        <source>White</source>
        <translation>Бели</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="265"/>
        <location filename="../gui/mainwindow.cpp" line="1342"/>
        <location filename="../gui/mainwindow.cpp" line="1350"/>
        <location filename="../gui/mainwindow.cpp" line="2947"/>
        <source>White to move</source>
        <translation>Ход на белите</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="278"/>
        <source>Flip board</source>
        <translation>Обърни дъската</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="279"/>
        <source>Copy FEN</source>
        <translation>Копирай FEN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="280"/>
        <source>Copy PGN</source>
        <translation>Копирай PGN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="282"/>
        <source>Clear drawn arrows/highlights</source>
        <translation>Изчисти начертаните стрелки/маркировки</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="283"/>
        <source>Reset board view</source>
        <translation>Нулирай изгледа на дъската</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="287"/>
        <location filename="../gui/mainwindow.cpp" line="2202"/>
        <source>FEN copied.</source>
        <translation>FEN е копиран.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="288"/>
        <location filename="../gui/mainwindow.cpp" line="352"/>
        <source>PGN copied to clipboard.</source>
        <translation>PGN е копиран в клипборда.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="303"/>
        <source>&amp;New game…</source>
        <translation>&amp;Нова игра…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="304"/>
        <source>&amp;Undo</source>
        <translation>&amp;Отмяна</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="318"/>
        <source>&amp;Flip board</source>
        <translation>&amp;Обърни дъската</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="325"/>
        <source>&amp;First move</source>
        <translation>&amp;Първи ход</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="328"/>
        <source>&amp;Previous move</source>
        <translation>&amp;Предишен ход</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="331"/>
        <source>&amp;Next move</source>
        <translation>&amp;Следващ ход</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="334"/>
        <source>&amp;Last move</source>
        <translation>&amp;Последен ход</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="338"/>
        <source>&amp;Resign</source>
        <translation>&amp;Предай се</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="340"/>
        <source>Offer &amp;draw</source>
        <translation>Предложи &amp;реми</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="343"/>
        <source>Copy &amp;FEN</source>
        <translation>Копирай &amp;FEN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="346"/>
        <source>&amp;Paste FEN / position…</source>
        <translation>&amp;Постави FEN / позиция…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="349"/>
        <source>Copy P&amp;GN</source>
        <translation>Копирай P&amp;GN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="354"/>
        <source>&amp;Load PGN…</source>
        <translation>&amp;Зареди PGN…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="357"/>
        <source>&amp;Save PGN…</source>
        <translation>&amp;Запази PGN…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="360"/>
        <source>Analyze &amp;game…</source>
        <translation>Анализирай &amp;партия…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="362"/>
        <source>Evaluate every move, show the mistakes and export an annotated PGN</source>
        <translation>Оцени всеки ход, покажи грешките и експортирай анотиран PGN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="365"/>
        <source>&amp;Previous game in database</source>
        <translation>&amp;Предишна игра в базата</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="368"/>
        <source>&amp;Next game in database</source>
        <translation>&amp;Следваща игра в базата</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="371"/>
        <source>E&amp;xit</source>
        <translation>И&amp;зход</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="375"/>
        <source>&amp;Engine manager…</source>
        <translation>&amp;Мениджър на двигатели…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="380"/>
        <source>&amp;Analysis mode</source>
        <translation>&amp;Режим анализ</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="385"/>
        <source>&amp;Hint</source>
        <translation>&amp;Подсказка</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="388"/>
        <source>&amp;Play engine move</source>
        <translation>&amp;Изпълни ход на двигателя</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="390"/>
        <source>Play the best move suggested by analysis for the side to move</source>
        <translation>Изпълни най-добрия ход от анализа за страната, която е на ход</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="393"/>
        <source>&amp;Tournament…</source>
        <translation>&amp;Турнир…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="396"/>
        <source>&amp;Stop tournament</source>
        <translation>&amp;Спри турнира</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="399"/>
        <source>Reset &amp;panel layout</source>
        <translation>Нулирай &amp;подредбата на панелите</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="401"/>
        <source>Restore the default panel positions and visibility</source>
        <translation>Възстанови стандартните позиции и видимост на панелите</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="402"/>
        <source>Reset panel layout (Ctrl+Shift+L)</source>
        <translation>Нулиране на подредбата на панелите (Ctrl+Shift+L)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="405"/>
        <source>&amp;Appearance…</source>
        <translation>&amp;Външен вид…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="438"/>
        <source>Check for &amp;updates…</source>
        <translation>Провери за &amp;обновления…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="440"/>
        <source>&amp;About ArenaGUI</source>
        <translation>&amp;За ArenaGUI</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="443"/>
        <source>Show &amp;coordinates</source>
        <translation>Покажи &amp;координатите</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="452"/>
        <source>&amp;Blindfold mode (hide pieces)</source>
        <translation>&amp;Игра без фигури (скрий фигурите)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="461"/>
        <source>Show &amp;legal moves</source>
        <translation>Покажи &amp;легалните ходове</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="470"/>
        <source>&amp;Animate moves</source>
        <translation>&amp;Анимирай ходовете</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="475"/>
        <source>&amp;Sound</source>
        <translation>&amp;Звук</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="480"/>
        <source>Sound on/off (Ctrl+M)</source>
        <translation>Звук вкл./изкл. (Ctrl+M)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="492"/>
        <source>Eval &amp;graph</source>
        <translation>&amp;Графика на оценката</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="501"/>
        <source>&amp;Captured pieces</source>
        <translation>&amp;Взети фигури</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="510"/>
        <source>Engine &amp;info panel</source>
        <translation>&amp;Информационен панел на двигателя</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="546"/>
        <source>&amp;Game</source>
        <translation>&amp;Игра</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="565"/>
        <source>&amp;Engine</source>
        <translation>&amp;Двигател</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="574"/>
        <source>Opening book from PGN…</source>
        <translation>Дебютна книга от PGN…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="576"/>
        <source>Clear opening book</source>
        <translation>Изчисти дебютната книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="579"/>
        <source>Opening book depth…</source>
        <translation>Дълбочина на дебютната книга…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="582"/>
        <source>Opening book depth</source>
        <translation>Дълбочина на дебютната книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="582"/>
        <source>Maximum plies to read from each PGN game:</source>
        <translation>Максимален брой полуходове от всяка PGN игра:</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="589"/>
        <location filename="../gui/mainwindow.cpp" line="602"/>
        <source>PGN book reloaded: %1 — %2 games, %3 positions (depth %4 plies).</source>
        <translation>PGN книгата е презаредена: %1 — игри: %2, позиции: %3 (дълбочина %4 полухода).</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="591"/>
        <location filename="../gui/mainwindow.cpp" line="604"/>
        <source>Opening book reload failed: %1</source>
        <translation>Презареждането на дебютната книга не успя: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="591"/>
        <location filename="../gui/mainwindow.cpp" line="604"/>
        <source>no positions found</source>
        <translation>не са намерени позиции</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="594"/>
        <source>Opening book depth set to %1 plies.</source>
        <translation>Дълбочината на дебютната книга е зададена на %1 полухода.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="597"/>
        <source>Reload opening book</source>
        <translation>Презареди дебютната книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="599"/>
        <source>No opening book loaded.</source>
        <translation>Не е заредена дебютна книга.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="608"/>
        <source>Load Polyglot book (.bin)…</source>
        <translation>Зареди Polyglot книга (.bin)…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="611"/>
        <source>Load Polyglot book</source>
        <translation>Зареди Polyglot книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="611"/>
        <source>Polyglot book (*.bin);;All files (*)</source>
        <translation>Polyglot книга (*.bin);;Всички файлове (*)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="616"/>
        <source>Polyglot book loaded: %1 (%2 entries).</source>
        <translation>Polyglot книгата е заредена: %1 (%2 записа).</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="618"/>
        <source>Polyglot book failed: %1</source>
        <translation>Polyglot книгата не успя: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="621"/>
        <source>Clear Polyglot book</source>
        <translation>Изчисти Polyglot книгата</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="625"/>
        <source>Polyglot book cleared.</source>
        <translation>Polyglot книгата е изчистена.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="628"/>
        <source>Syzygy tablebases path…</source>
        <translation>Път до Syzygy таблици…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="632"/>
        <source>Choose Syzygy tablebases folder</source>
        <translation>Избери папка с Syzygy таблици</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="635"/>
        <source>Syzygy tablebases path set: %1</source>
        <translation>Пътят до Syzygy таблиците е зададен: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="637"/>
        <source>Clear Syzygy tablebases path</source>
        <translation>Изчисти пътя до Syzygy таблиците</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="641"/>
        <source>Syzygy tablebases path cleared.</source>
        <translation>Пътят до Syzygy таблиците е изчистен.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="643"/>
        <source>EPD test suite…</source>
        <translation>EPD тестове…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="646"/>
        <source>&amp;View</source>
        <translation>&amp;Изглед</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="663"/>
        <source>&amp;Language</source>
        <translation>&amp;Език</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="676"/>
        <source>Language</source>
        <translation>Език</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="677"/>
        <source>The language change will take effect after ArenaGUI is restarted.</source>
        <translation>Промяната на езика ще влезе в сила след рестартиране на ArenaGUI.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="680"/>
        <source>Automatic (system language)</source>
        <translation>Автоматично (системен език)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="684"/>
        <source>&amp;Help</source>
        <translation>&amp;Помощ</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="691"/>
        <source>Main</source>
        <translation>Основен</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="721"/>
        <source>Sound is on (Ctrl+M)</source>
        <translation>Звукът е включен (Ctrl+M)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="721"/>
        <source>Sound is off (Ctrl+M)</source>
        <translation>Звукът е изключен (Ctrl+M)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="738"/>
        <source>ENGINES</source>
        <translation>ДВИГАТЕЛИ</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="746"/>
        <location filename="../gui/mainwindow.cpp" line="2594"/>
        <location filename="../gui/mainwindow.cpp" line="2656"/>
        <source>White engine</source>
        <translation>Двигател за белите</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="747"/>
        <location filename="../gui/mainwindow.cpp" line="2594"/>
        <location filename="../gui/mainwindow.cpp" line="2663"/>
        <source>Black engine</source>
        <translation>Двигател за черните</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="752"/>
        <source> min</source>
        <translation> мин</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="756"/>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="757"/>
        <source>Base time</source>
        <translation>Основно време</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="758"/>
        <source>Increment</source>
        <translation>Добавка</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="764"/>
        <source>Analysis lines</source>
        <translation>Линии за анализ</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="766"/>
        <source>Start game (engines)</source>
        <translation>Стартирай игра (двигатели)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="775"/>
        <source>Add engines in the engine manager first.</source>
        <translation>Първо добави двигатели в мениджъра на двигатели.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="778"/>
        <source>Stop engines</source>
        <translation>Спри двигателите</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="784"/>
        <source>Evaluation history for the current game</source>
        <translation>История на оценката за текущата игра</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="785"/>
        <source>Eval graph</source>
        <translation>Графика на оценката</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="787"/>
        <source>Captured pieces (experimental)</source>
        <translation>Взети фигури (експериментално)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="788"/>
        <source>Captured</source>
        <translation>Взети</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="790"/>
        <source>Live position and search numbers (experimental)</source>
        <translation>Текуща позиция и числа от търсенето (експериментално)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="791"/>
        <source>Info</source>
        <translation>Инфо</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="799"/>
        <source>MOVES</source>
        <translation>ХОДОВЕ</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="820"/>
        <source>ANALYSIS</source>
        <translation>АНАЛИЗ</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="827"/>
        <source>GAMES</source>
        <translation>ИГРИ</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="835"/>
        <source>Filter by player or year…</source>
        <translation>Филтър по играч или година…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="837"/>
        <source>Clear</source>
        <translation>Изчисти</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="853"/>
        <source>Copy game PGN</source>
        <translation>Копирай PGN на играта</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="854"/>
        <source>Save current game to this slot in database</source>
        <translation>Запази текущата игра в този слот от базата</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="860"/>
        <source>Game PGN copied to clipboard.</source>
        <translation>PGN на играта е копиран в клипборда.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="876"/>
        <source>Failed to save database: %1</source>
        <translation>Базата не успя да се запази: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="896"/>
        <source>Current game saved to database.</source>
        <translation>Текущата игра е запазена в базата.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="912"/>
        <location filename="../gui/mainwindow.cpp" line="2247"/>
        <location filename="../gui/mainwindow.cpp" line="2336"/>
        <location filename="../gui/mainwindow.cpp" line="2364"/>
        <source>Load PGN</source>
        <translation>Зареди PGN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="927"/>
        <location filename="../gui/mainwindow.cpp" line="2351"/>
        <location filename="../gui/mainwindow.cpp" line="2379"/>
        <source>Game %1/%2</source>
        <translation>Игра %1/%2</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="933"/>
        <source>TOURNAMENT</source>
        <translation>ТУРНИР</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="942"/>
        <location filename="../gui/mainwindow.cpp" line="1600"/>
        <location filename="../gui/mainwindow.cpp" line="1733"/>
        <source>Engine</source>
        <translation>Двигател</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="942"/>
        <source>Pts</source>
        <translation>Точки</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="942"/>
        <source>G</source>
        <translation>И</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="942"/>
        <source>W</source>
        <translation>П</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="942"/>
        <source>D</source>
        <translation>Р</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="942"/>
        <source>L</source>
        <translation>З</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="943"/>
        <source>Tournament points: win = 1, draw = 0.5. Ranking: points, then wins, then performance.</source>
        <translation>Турнирни точки: победа = 1, реми = 0.5. Класиране: точки, после победи, после представяне.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="953"/>
        <location filename="../gui/mainwindow.cpp" line="956"/>
        <source>Live PGN</source>
        <translation>PGN на живо</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="957"/>
        <location filename="../gui/mainwindow.cpp" line="967"/>
        <source>No tournament data yet. Start a tournament first.</source>
        <translation>Все още няма турнирни данни. Първо стартирай турнир.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="963"/>
        <source>Statistics…</source>
        <translation>Статистика…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="966"/>
        <source>Tournament statistics</source>
        <translation>Турнирна статистика</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="973"/>
        <location filename="../gui/mainwindow.cpp" line="975"/>
        <source>Export standings</source>
        <translation>Експортирай класирането</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="975"/>
        <source>Text (*.txt);;CSV (*.csv)</source>
        <translation>Текст (*.txt);;CSV (*.csv)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1140"/>
        <source>Panel layout restored to defaults.</source>
        <translation>Подредбата на панелите е възстановена по подразбиране.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1184"/>
        <source>Update available</source>
        <translation>Налично обновление</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1187"/>
        <source>&lt;b&gt;ArenaGUI %1&lt;/b&gt; is available — you are using %2.</source>
        <translation>&lt;b&gt;ArenaGUI %1&lt;/b&gt; е налично — използваш %2.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1190"/>
        <source>Download</source>
        <translation>Изтегли</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1191"/>
        <source>Later</source>
        <translation>По-късно</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1205"/>
        <source>ArenaGUI %1 is up to date.</source>
        <translation>ArenaGUI %1 е актуална версия.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1206"/>
        <source>No updates</source>
        <translation>Няма обновления</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1207"/>
        <source>You already have the latest version (%1).</source>
        <translation>Вече имаш най-новата версия (%1).</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1216"/>
        <source>Update check failed</source>
        <translation>Проверката за обновления не успя</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1217"/>
        <source>Could not check for updates:
%1</source>
        <translation>Не може да се провери за обновления:
%1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1222"/>
        <source>Checking for updates…</source>
        <translation>Проверка за обновления…</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1342"/>
        <location filename="../gui/mainwindow.cpp" line="1350"/>
        <location filename="../gui/mainwindow.cpp" line="2947"/>
        <source>Black to move</source>
        <translation>Ход на черните</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1382"/>
        <source>Opening recognised from the position</source>
        <translation>Дебютът е разпознат от позицията</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1482"/>
        <source>Engine not found: %1</source>
        <translation>Двигателят не е намерен: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1482"/>
        <source>(not selected)</source>
        <translation>(не е избран)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1488"/>
        <source>%1: %2</source>
        <translation>%1: %2</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1533"/>
        <location filename="../gui/mainwindow.cpp" line="1534"/>
        <location filename="../gui/mainwindow.cpp" line="2644"/>
        <location filename="../gui/mainwindow.cpp" line="2645"/>
        <source>Human</source>
        <translation>Човек</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1535"/>
        <source>ArenaGUI casual game</source>
        <translation>Приятелска игра в ArenaGUI</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1540"/>
        <location filename="../gui/mainwindow.cpp" line="2210"/>
        <source>Invalid FEN</source>
        <translation>Невалиден FEN</translation>
    </message>
    <message>
        <source>White engine not found.</source>
        <translation type="vanished">Двигателят за белите не е намерен.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1568"/>
        <location filename="../gui/mainwindow.cpp" line="1578"/>
        <source>Engine failed</source>
        <translation>Двигателят се провали</translation>
    </message>
    <message>
        <source>Black engine not found.</source>
        <translation type="vanished">Двигателят за черните не е намерен.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1588"/>
        <source>Chess960 #%1 started: %2 vs %3</source>
        <translation>Chess960 №%1 започна: %2 срещу %3</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1590"/>
        <source>Game started: %1 vs %2</source>
        <translation>Играта започна: %1 срещу %2</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1652"/>
        <source>%1: ponder hit - thinking...</source>
        <translation>%1: попадение на пондър — мисли...</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1663"/>
        <source>Engine timed out - fallback move played.</source>
        <translation>Двигателят изпусна времето — изигран е резервен ход.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1721"/>
        <source>Polyglot book</source>
        <translation>Polyglot книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1726"/>
        <source>PGN book</source>
        <translation>PGN книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1733"/>
        <source>%1 plays a move from %2</source>
        <translation>%1 играе ход от %2</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1751"/>
        <source>Opening book from PGN</source>
        <translation>Дебютна книга от PGN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1752"/>
        <source>PGN files (*.pgn);;All files (*)</source>
        <translation>PGN файлове (*.pgn);;Всички файлове (*)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1759"/>
        <source>PGN opening book</source>
        <translation>PGN дебютна книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1760"/>
        <location filename="../gui/mainwindow.cpp" line="2875"/>
        <source>No games could be read from this file.</source>
        <translation>От този файл не могат да се прочетат игри.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1765"/>
        <source>PGN book: %1 — %2 games, %3 positions (depth %4 plies)</source>
        <translation>PGN книга: %1 — игри: %2, позиции: %3 (дълбочина %4 полухода)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1774"/>
        <source>PGN opening book cleared.</source>
        <translation>PGN дебютната книга е изчистена.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1800"/>
        <source>%1 is thinking...</source>
        <translation>%1 мисли...</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1813"/>
        <source>Engine timed out — fallback move played.</source>
        <translation>Двигателят изпусна времето — изигран е резервен ход.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1865"/>
        <source>Engine problem</source>
        <translation>Проблем с двигателя</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1868"/>
        <source>White engine failed</source>
        <translation>Двигателят за белите се провали</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1869"/>
        <source>Black engine failed</source>
        <translation>Двигателят за черните се провали</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1904"/>
        <source>depth %1 · %2 kn/s · %3</source>
        <translation>дълбочина %1 · %2 kn/s · %3</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1911"/>
        <source>Stop the tournament before analysing.</source>
        <translation>Спри турнира преди анализ.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1922"/>
        <source>Analysis mode — engines will not move.</source>
        <translation>Режим анализ — двигателите няма да играят.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1929"/>
        <source>Analysis off</source>
        <translation>Анализът е изключен</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="1943"/>
        <source>Analysis engine failed: %1</source>
        <translation>Двигателят за анализ се провали: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2021"/>
        <source>Start or load a game to play an engine move.</source>
        <translation>Стартирай или зареди игра, за да изиграеш ход на двигателя.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2028"/>
        <source>The engine is already thinking...</source>
        <translation>Двигателят вече мисли...</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2038"/>
        <location filename="../gui/mainwindow.cpp" line="2087"/>
        <source>Played engine move: %1</source>
        <translation>Изигран ход на двигателя: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2046"/>
        <source>The engine is still thinking...</source>
        <translation>Двигателят още мисли...</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2053"/>
        <source>No engine available. Pick an engine for this side first.</source>
        <translation>Няма наличен двигател. Първо избери двигател за тази страна.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2063"/>
        <source>Engine failed to start: %1</source>
        <translation>Двигателят не успя да стартира: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2066"/>
        <source>Engine %1 is thinking...</source>
        <translation>Двигателят %1 мисли...</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2071"/>
        <source>The engine has no move in this position.</source>
        <translation>Двигателят няма ход в тази позиция.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2077"/>
        <source>The engine move is not legal for this position.</source>
        <translation>Ходът на двигателя не е легален в тази позиция.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2083"/>
        <source>The engine move could not be played.</source>
        <translation>Ходът на двигателя не може да бъде изигран.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2092"/>
        <source>Engine move failed: %1</source>
        <translation>Ходът на двигателя се провали: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2101"/>
        <source>The engine did not start in time.</source>
        <translation>Двигателят не стартира навреме.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2116"/>
        <source>The engine did not answer in time.</source>
        <translation>Двигателят не отговори навреме.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2147"/>
        <source>Hint: %1</source>
        <translation>Подсказка: %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2197"/>
        <source>Draw agreed</source>
        <translation>Съгласено реми</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2207"/>
        <source>Clipboard is empty.</source>
        <translation>Клипбордът е празен.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2224"/>
        <source>Position loaded — you can play from here (both sides).</source>
        <translation>Позицията е заредена — можеш да играеш оттук (за двете страни).</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2234"/>
        <source>Save PGN</source>
        <translation>Запази PGN</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2234"/>
        <source>Cannot write %1</source>
        <translation>Не може да се запише %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2239"/>
        <source>Saved %1</source>
        <translation>Запазено в %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2270"/>
        <source>PGN loaded (game %1/%2) — you can use Next/Prev in Game menu.</source>
        <translation>PGN е зареден (игра %1/%2) — можеш да използваш Следваща/Предишна от меню Игра.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2273"/>
        <location filename="../gui/mainwindow.cpp" line="2276"/>
        <source>PGN loaded at final position — you can continue playing (both sides).</source>
        <translation>PGN е зареден в крайната позиция — можеш да продължиш да играеш (за двете страни).</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2283"/>
        <location filename="../gui/mainwindow.cpp" line="2300"/>
        <source>Game analysis</source>
        <translation>Анализ на партия</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2284"/>
        <source>Play or load a game before starting the analysis.</source>
        <translation>Изиграйте или заредете партия преди да започнете анализа.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2301"/>
        <source>The game changed during the analysis, so the annotations were not applied.</source>
        <translation>Партията се промени по време на анализа, затова анотациите не бяха приложени.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2324"/>
        <source>Analysis annotations applied to the current game.</source>
        <translation>Анотациите от анализа са приложени към текущата партия.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2330"/>
        <source>No more games in the database.</source>
        <translation>Няма повече игри в базата.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2358"/>
        <source>Already at the first game.</source>
        <translation>Вече си на първата игра.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2415"/>
        <source>Restored last database: game %1/%2</source>
        <translation>Възстановена е последната база: игра %1/%2</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2514"/>
        <location filename="../gui/mainwindow.cpp" line="2525"/>
        <location filename="../gui/mainwindow.cpp" line="2539"/>
        <location filename="../gui/mainwindow.cpp" line="2558"/>
        <location filename="../gui/mainwindow.cpp" line="2697"/>
        <source>Restore game</source>
        <translation>Възстановяване на партия</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2515"/>
        <source>A recovery file was found but could not be read:
%1</source>
        <translation>Намерен е файл за възстановяване, но не може да бъде прочетен:
%1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2526"/>
        <source>The recovery file is damaged and will be removed.</source>
        <translation>Файлът за възстановяване е повреден и ще бъде премахнат.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2536"/>
        <source>unknown time</source>
        <translation>неизвестно време</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2541"/>
        <source>ArenaGUI did not close normally. Restore the unfinished game?</source>
        <translation>ArenaGUI не се затвори нормално. Да се възстанови ли незавършената партия?</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2542"/>
        <source>%1 – %2
%3 moves · saved %4</source>
        <translation>%1 – %2
%3 хода · запазено на %4</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2543"/>
        <source>Restore</source>
        <translation>Възстанови</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2544"/>
        <source>Discard</source>
        <translation>Отхвърли</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2559"/>
        <source>The saved game could not be restored:
%1</source>
        <translation>Запазената партия не може да бъде възстановена:
%1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2568"/>
        <source>The recovery file does not contain a game.</source>
        <translation>Файлът за възстановяване не съдържа партия.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2694"/>
        <source>Game restored after an unexpected exit.</source>
        <translation>Партията е възстановена след неочаквано затваряне.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2695"/>
        <source>Restored game from the recovery file.</source>
        <translation>Партията е възстановена от файла за възстановяване.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2698"/>
        <source>These engines are not available: %1
The game was restored with human control for those sides.</source>
        <translation>Тези двигатели не са налични: %1
Партията е възстановена с човешко управление за тези страни.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2762"/>
        <source>Engines stopped — you can play on by hand.</source>
        <translation>Двигателите са спрени — можеш да продължиш да играеш ръчно.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2786"/>
        <source>A tournament is already running.</source>
        <translation>Вече има стартиран турнир.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2789"/>
        <source>%1 games, %2 positions (first %3 plies)</source>
        <translation>Игри: %1 · позиции: %2 (първите %3 полухода)</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2795"/>
        <source>Tournament %1</source>
        <translation>Турнир %1</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2804"/>
        <location filename="../gui/mainwindow.cpp" line="2840"/>
        <location filename="../gui/mainwindow.cpp" line="2889"/>
        <location filename="../gui/mainwindow.cpp" line="2897"/>
        <source>Tournament</source>
        <translation>Турнир</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2806"/>
        <source>A saved tournament named &quot;%1&quot; was found.</source>
        <translation>Намерен е запазен турнир с име „%1“.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2807"/>
        <source>%1 of %2 games have been played. Continue from the next unplayed game, or start over from the beginning?</source>
        <translation>Изиграни игри: %1 от %2. Да продължи от следващата неизиграна игра или да започне отначало?</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2809"/>
        <source>Resume</source>
        <translation>Продължи</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2810"/>
        <source>Start over</source>
        <translation>Отначало</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2841"/>
        <source>A saved tournament with this name exists but could not be read:
%1

Starting now will overwrite it. Continue?</source>
        <translation>Съществува запазен турнир с това име, но не може да бъде прочетен:
%1

Стартирането сега ще го презапише. Да продължа?</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2859"/>
        <location filename="../gui/mainwindow.cpp" line="2874"/>
        <source>Tournament book</source>
        <translation>Турнирна книга</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2860"/>
        <source>The saved opening book could not be loaded:
%1

The tournament will continue without it.</source>
        <translation>Запазената дебютна книга не може да се зареди:
%1

Турнирът ще продължи без нея.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2889"/>
        <source>Select at least two engines.</source>
        <translation>Избери поне два двигателя.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2898"/>
        <source>The saved tournament uses engines that are not installed:
%1

Add them in Engine Manager and try again.</source>
        <translation>Запазеният турнир използва двигатели, които не са инсталирани:
%1

Добави ги в Мениджъра на двигатели и опитай отново.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2918"/>
        <source> · %1 in parallel</source>
        <translation> · %1 едновременно</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2919"/>
        <source>Game %1/%2: %3 vs %4%5</source>
        <translation>Игра %1/%2: %3 срещу %4%5</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="2981"/>
        <source>%1 · %2 to move</source>
        <translation>%1 · %2 на ход</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="3012"/>
        <source>Tournament finished.</source>
        <translation>Турнирът завърши.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="3049"/>
        <source>Tournament stopped.</source>
        <translation>Турнирът е спрян.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="3062"/>
        <source>Nothing to stop.</source>
        <translation>Няма какво да се спре.</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="3111"/>
        <source>Morphy – Duke of Brunswick, Paris Opera 1858</source>
        <translation>Морфи – херцог фон Брауншвайг, Парижка опера 1858</translation>
    </message>
    <message>
        <location filename="../gui/mainwindow.cpp" line="3493"/>
        <source>%1 is pondering...</source>
        <translation>%1 мисли по време на хода на противника...</translation>
    </message>
</context>
<context>
    <name>arena::MoveListWidget</name>
    <message>
        <location filename="../gui/panels.cpp" line="130"/>
        <source>#</source>
        <translation>#</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="130"/>
        <source>White</source>
        <translation>Бели</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="130"/>
        <source>Black</source>
        <translation>Черни</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="159"/>
        <source>Clear annotation</source>
        <translation>Изчисти анотацията</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="162"/>
        <source>Edit comment...</source>
        <translation>Редактирай коментара...</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="166"/>
        <source>Move comment</source>
        <translation>Коментар на хода</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="166"/>
        <source>Comment:</source>
        <translation>Коментар:</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="170"/>
        <source>Clear comment</source>
        <translation>Изчисти коментара</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="178"/>
        <source>Promote variation</source>
        <translation>Повиши варианта</translation>
    </message>
    <message>
        <location filename="../gui/panels.cpp" line="190"/>
        <source>Delete variation</source>
        <translation>Изтрий варианта</translation>
    </message>
</context>
<context>
    <name>arena::NewGameDialog</name>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="656"/>
        <source>New Game</source>
        <translation>Нова игра</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="663"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="664"/>
        <source>Human</source>
        <translation>Човек</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="663"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="664"/>
        <source>Engine</source>
        <translation>Двигател</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="673"/>
        <source>White</source>
        <translation>Бели</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="675"/>
        <source>Black</source>
        <translation>Черни</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="678"/>
        <source>Use chess clock</source>
        <translation>Използвай шахматен часовник</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="683"/>
        <source> min</source>
        <translation> мин</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="687"/>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="689"/>
        <source>Base time</source>
        <translation>Основно време</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="690"/>
        <source>Increment</source>
        <translation>Добавка</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="695"/>
        <source>No odds</source>
        <translation>Без преимущество</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="696"/>
        <source>Without a pawn</source>
        <translation>Без пешка</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="697"/>
        <source>Without a knight</source>
        <translation>Без кон</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="698"/>
        <source>Without a bishop</source>
        <translation>Без офицер</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="699"/>
        <source>Without a rook</source>
        <translation>Без топ</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="700"/>
        <source>Without the queen</source>
        <translation>Без дама</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="702"/>
        <source>White odds</source>
        <translation>Преимущество за белите</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="703"/>
        <source>Black odds</source>
        <translation>Преимущество за черните</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="705"/>
        <source>Chess960 (Fischer Random)</source>
        <translation>Chess960 (Фишер случайна)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="710"/>
        <source>Random</source>
        <translation>Случайно</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="728"/>
        <source>Leave empty for the standard start position</source>
        <translation>Остави празно за стандартната начална позиция</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="729"/>
        <source>Start FEN</source>
        <translation>Начален FEN</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="733"/>
        <source>Start game</source>
        <translation>Започни игра</translation>
    </message>
</context>
<context>
    <name>arena::PgnDialog</name>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1182"/>
        <source>Load PGN</source>
        <translation>Зареди PGN</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1182"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1208"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1268"/>
        <source>Save PGN</source>
        <translation>Запази PGN</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1193"/>
        <source>Paste PGN here, or use “Open file”…</source>
        <translation>Постави PGN тук или използвай „Отвори файл“…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1196"/>
        <source>Open file…</source>
        <translation>Отвори файл…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1196"/>
        <source>Save to file…</source>
        <translation>Запази във файл…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1197"/>
        <source>Load</source>
        <translation>Зареди</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1197"/>
        <source>Save</source>
        <translation>Запази</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1198"/>
        <source>Cancel</source>
        <translation>Отказ</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1208"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1268"/>
        <source>PGN files (*.pgn)</source>
        <translation>PGN файлове (*.pgn)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1224"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1265"/>
        <source>Open PGN</source>
        <translation>Отвори PGN</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1224"/>
        <source>PGN files (*.pgn);;All files (*)</source>
        <translation>PGN файлове (*.pgn);;Всички файлове (*)</translation>
    </message>
</context>
<context>
    <name>arena::ThemeDialog</name>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="452"/>
        <source>Appearance</source>
        <translation>Външен вид</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="481"/>
        <source>Board</source>
        <translation>Дъска</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="495"/>
        <source>Show coordinates</source>
        <translation>Покажи координатите</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="496"/>
        <source>Show legal move dots</source>
        <translation>Покажи точките за легални ходове</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="497"/>
        <source>Animate moves</source>
        <translation>Анимирай ходовете</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="498"/>
        <source>Blindfold mode (hide pieces)</source>
        <translation>Игра без фигури (скрий фигурите)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="511"/>
        <source>Folder…</source>
        <translation>Папка…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="512"/>
        <source>Load your own piece images (PNG/SVG) from a folder</source>
        <translation>Зареди собствени изображения на фигурите (PNG/SVG) от папка</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="525"/>
        <source>UI style</source>
        <translation>Стил на интерфейса</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="526"/>
        <source>Pieces</source>
        <translation>Фигури</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="533"/>
        <source>Piece size</source>
        <translation>Размер на фигурите</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="534"/>
        <source>Interface</source>
        <translation>Интерфейс</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="611"/>
        <source>Choose a folder with your piece images.</source>
        <translation>Избери папка с изображения на фигурите.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="615"/>
        <source>%1 of 12 pieces found: %2</source>
        <translation>Намерени %1 от 12 фигури: %2</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="624"/>
        <source>Choose piece folder</source>
        <translation>Избери папка с фигури</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="628"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="641"/>
        <source>Piece folder</source>
        <translation>Папка с фигури</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="629"/>
        <source>No piece images were found in that folder.

Expected names such as wK.png / bK.png, white_king.png, Chess_klt45.svg, or K.png for white and k.png for black.</source>
        <translation>В тази папка не са намерени изображения на фигури.

Очакват се имена като wK.png / bK.png, white_king.png, Chess_klt45.svg или K.png за белите и k.png за черните.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="642"/>
        <source>Found %1 of 12 pieces. Pieces that were not found keep the classic look.</source>
        <translation>Намерени са %1 от 12 фигури. Фигурите, които не са намерени, запазват класическия си вид.</translation>
    </message>
</context>
<context>
    <name>arena::TournamentDialog</name>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="818"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="822"/>
        <source>Tournament</source>
        <translation>Турнир</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="827"/>
        <source>Tournament name (used for the PGN and the saved state)</source>
        <translation>Име на турнира (използва се за PGN и запазеното състояние)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="835"/>
        <source>Participants</source>
        <translation>Участници</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="845"/>
        <source>Tick at least two engines. The ArenaEngine is built in and strong; add weaker engines for a fair match.</source>
        <translation>Отбележи поне два двигателя. ArenaEngine е вграден и силен; добави по-слаби двигатели за равностойна игра.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="851"/>
        <source>Format &amp; conditions</source>
        <translation>Формат и условия</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="854"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="957"/>
        <source>Round robin</source>
        <translation>Всеки срещу всеки</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="854"/>
        <source>Gauntlet (first engine vs all)</source>
        <translation>Гаунтлет (първият двигател срещу всички)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="858"/>
        <source>Play both colours</source>
        <translation>Играй с двата цвята</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="863"/>
        <source> min</source>
        <translation> мин</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="867"/>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="868"/>
        <source>Engine clock</source>
        <translation>Часовник на двигателите</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="873"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="881"/>
        <source> cp</source>
        <translation> cp</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="877"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="885"/>
        <source> moves</source>
        <translation> хода</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="889"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="895"/>
        <source> plies</source>
        <translation> полухода</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="890"/>
        <source>Use opening book for variety</source>
        <translation>Използвай дебютна книга за разнообразие</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="896"/>
        <source>How many half-moves to play from the book at the start of each game (36 = 18 full moves). Uses the loaded PGN book if available, otherwise the built-in book.</source>
        <translation>Колко полухода да се играят от книгата в началото на всяка игра (36 = 18 пълни хода). Използва заредената PGN книга, ако има такава, иначе вградената книга.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="901"/>
        <source>No PGN opening book loaded</source>
        <translation>Не е заредена PGN дебютна книга</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="903"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="915"/>
        <source>…</source>
        <translation>…</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="904"/>
        <source>Clear</source>
        <translation>Изчисти</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="909"/>
        <source>Uses the global PGN book from the Engine menu if set.</source>
        <translation>Използва глобалната PGN книга от меню Двигател, ако е зададена.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="914"/>
        <source>Optional PGN file for all games</source>
        <translation>Незадължителен PGN файл за всички игри</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="920"/>
        <source>Write live PGN for broadcast</source>
        <translation>Записвай PGN на живо за предаване</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="922"/>
        <source>Rewrites &lt;name&gt;-live.pgn after every move. Another chess program or a broadcast tool can follow the current game from it.</source>
        <translation>Пренаписва &lt;name&gt;-live.pgn след всеки ход. Друга шахматна програма или инструмент за предаване може да следи текущата игра от него.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="927"/>
        <source> games</source>
        <translation> игри</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="928"/>
        <source>How many tournament games run at the same time. Each game uses two engine processes, so more parallel games need more CPU.</source>
        <translation>Колко турнирни игри да вървят едновременно. Всяка игра използва два процеса на двигатели, така че повече паралелни игри изискват повече процесор.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="931"/>
        <source>Format</source>
        <translation>Формат</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="932"/>
        <source>Cycles</source>
        <translation>Цикли</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="935"/>
        <source>Base time</source>
        <translation>Основно време</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="936"/>
        <source>Increment</source>
        <translation>Добавка</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="937"/>
        <source>Resign if |eval| ≥</source>
        <translation>Предаване при |оценка| ≥</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="938"/>
        <source>Resign for consecutive</source>
        <translation>Предаване при последователни</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="939"/>
        <source>Draw if |eval| ≤</source>
        <translation>Реми при |оценка| ≤</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="940"/>
        <source>Draw for consecutive</source>
        <translation>Реми при последователни</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="941"/>
        <source>Adjudicate draw after</source>
        <translation>Присъди реми след</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="943"/>
        <source>Book depth</source>
        <translation>Дълбочина на книгата</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="944"/>
        <location filename="../gui/dialogs/dialogs.cpp" line="1099"/>
        <source>PGN opening book</source>
        <translation>PGN дебютна книга</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="946"/>
        <source>PGN output</source>
        <translation>PGN изход</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="948"/>
        <source>Play in parallel</source>
        <translation>Играй паралелно</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="953"/>
        <source>Summary</source>
        <translation>Обобщение</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="957"/>
        <source>Gauntlet</source>
        <translation>Гаунтлет</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="958"/>
        <source>%1 min + %2 s</source>
        <translation>%1 мин + %2 с</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="958"/>
        <source>no clock</source>
        <translation>без часовник</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="959"/>
        <source>book %1 plies</source>
        <translation>книга %1 полухода</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="959"/>
        <source>no book</source>
        <translation>без книга</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="960"/>
        <source>Engines: %1 · %2, %3 cycle(s), %4 · %5 · resign %6cp/%7m · draw %8cp/%9m/%10 plies · %11 · %12 · %13</source>
        <translation>Двигатели: %1 · %2 · цикли: %3 · %4 · %5 · предаване %6cp/%7 хода · реми %8cp/%9 хода/%10 полухода · %11 · %12 · %13</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="962"/>
        <source>swap colors</source>
        <translation>разменени цветове</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="962"/>
        <source>no swap</source>
        <translation>без размяна</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="967"/>
        <source>live PGN</source>
        <translation>PGN на живо</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="967"/>
        <source>no live PGN</source>
        <translation>без PGN на живо</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="968"/>
        <source>%1 parallel games</source>
        <translation>Паралелни игри: %1</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="969"/>
        <source>one game at a time</source>
        <translation>една игра наведнъж</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1058"/>
        <source>Give the tournament a name. Its PGN and saved state will use it, so it can be continued later.</source>
        <translation>Дай име на турнира. Неговите PGN и запазено състояние ще го използват, за да може да бъде продължен по-късно.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1064"/>
        <source>Saved tournament: %1/%2 games played. Starting will offer to resume from the next game.</source>
        <translation>Запазен турнир: игри %1/%2. При стартиране ще бъде предложено продължаване от следващата игра.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1069"/>
        <source>New tournament. Its PGN and saved state will be named &quot;%1&quot;.</source>
        <translation>Нов турнир. Неговите PGN и запазено състояние ще се казват „%1“.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1092"/>
        <source>Opening book from PGN</source>
        <translation>Дебютна книга от PGN</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1093"/>
        <source>PGN files (*.pgn);;All files (*)</source>
        <translation>PGN файлове (*.pgn);;Всички файлове (*)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1100"/>
        <source>No games could be read from this file.</source>
        <translation>От този файл не могат да се прочетат игри.</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1105"/>
        <source>%1 games, %2 positions (first %3 plies)</source>
        <translation>Игри: %1 · позиции: %2 (първите %3 полухода)</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1111"/>
        <source>No PGN opening book will be used (built-in book may still apply if enabled).</source>
        <translation>Няма да се използва PGN дебютна книга (вградената книга може да се използва, ако е включена).</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1115"/>
        <source>Start tournament</source>
        <translation>Стартирай турнира</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1146"/>
        <source>Save tournament PGN</source>
        <translation>Запази PGN на турнира</translation>
    </message>
    <message>
        <location filename="../gui/dialogs/dialogs.cpp" line="1147"/>
        <source>PGN files (*.pgn)</source>
        <translation>PGN файлове (*.pgn)</translation>
    </message>
</context>
<context>
    <name>arena::TournamentGame</name>
    <message>
        <location filename="../gui/tournament.cpp" line="263"/>
        <location filename="../gui/tournament.cpp" line="270"/>
        <source>Adjudicated: resign</source>
        <translation>Присъдено: предаване</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="276"/>
        <source>Adjudicated: draw</source>
        <translation>Присъдено: реми</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="287"/>
        <source>Move limit reached</source>
        <translation>Достигнат лимит на ходовете</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="295"/>
        <source>White lost on time</source>
        <translation>Белите изпуснаха времето</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="296"/>
        <source>Black lost on time</source>
        <translation>Черните изпуснаха времето</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="342"/>
        <source>Engine start failed: %1</source>
        <translation>Двигателят не стартира: %1</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="423"/>
        <source>Engine returned no move</source>
        <translation>Двигателят не върна ход</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="435"/>
        <source>Illegal move from engine</source>
        <translation>Нелегален ход от двигателя</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="443"/>
        <source>Engine failure</source>
        <translation>Провал на двигателя</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="450"/>
        <source>Engine %1 is still thinking; asking it to finish the move.</source>
        <translation>Двигателят %1 още мисли; искаме да завърши хода.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="467"/>
        <source>Engine did not answer (stall)</source>
        <translation>Двигателят не отговори (забавяне)</translation>
    </message>
</context>
<context>
    <name>arena::TournamentRunner</name>
    <message>
        <location filename="../gui/tournament.cpp" line="586"/>
        <source>Unknown opening</source>
        <translation>Неизвестен дебют</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="700"/>
        <source>Nothing to play: add at least two engines.</source>
        <translation>Няма какво да се играе: добави поне два двигателя.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="706"/>
        <source>Tournament resumed: %1 of %2 games already played.</source>
        <translation>Турнирът е продължен: %1 от %2 игри вече са изиграни.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="709"/>
        <source>Tournament started: %1 games%2.</source>
        <translation>Турнирът започна. Игри: %1%2.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="711"/>
        <source>, %1 at a time</source>
        <translation>, по %1 наведнъж</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="808"/>
        <source>Tournament stopped.</source>
        <translation>Турнирът е спрян.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="838"/>
        <source>Engine missing, skipping game %1.</source>
        <translation>Липсва двигател, игра %1 е пропусната.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="950"/>
        <source>Game %1 finished: %2 (%3)</source>
        <translation>Игра %1 завърши: %2 (%3)</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="980"/>
        <source>Game %1 could not start: %2</source>
        <translation>Игра %1 не можа да започне: %2</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="1003"/>
        <source>Tournament finished.</source>
        <translation>Турнирът завърши.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="1057"/>
        <source>No saved tournament named &quot;%1&quot;.</source>
        <translation>Няма запазен турнир с име „%1“.</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="1061"/>
        <source>Could not read the saved tournament: %1</source>
        <translation>Запазеният турнир не може да бъде прочетен: %1</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="1067"/>
        <source>The saved tournament file is damaged: %1</source>
        <translation>Файлът на запазения турнир е повреден: %1</translation>
    </message>
    <message>
        <location filename="../gui/tournament.cpp" line="1085"/>
        <source>The saved tournament has no pairings.</source>
        <translation>Запазеният турнир няма двойки.</translation>
    </message>
</context>
<context>
    <name>arena::TournamentStatsDialog</name>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="57"/>
        <source>Tournament statistics</source>
        <translation>Турнирна статистика</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="69"/>
        <source>#</source>
        <translation>#</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="69"/>
        <source>Engine</source>
        <translation>Двигател</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="69"/>
        <source>G</source>
        <translation>И</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="69"/>
        <source>W</source>
        <translation>П</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="69"/>
        <source>D</source>
        <translation>Р</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="70"/>
        <source>L</source>
        <translation>З</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="70"/>
        <source>Score</source>
        <translation>Точки</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="70"/>
        <source>Perf</source>
        <translation>Перф.</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="70"/>
        <source>±95%</source>
        <translation>±95%</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="71"/>
        <source>LOS</source>
        <translation>LOS</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="90"/>
        <source>Performance rating relative to the field (0 = 50%). Scores of 0%/100% are shown as ±800.</source>
        <translation>Рейтинг на представянето спрямо полето (0 = 50%). Резултати 0%/100% се показват като ±800.</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="97"/>
        <source>95% confidence interval half-width, in Elo.</source>
        <translation>Половината от 95% доверителен интервал, в Ело.</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="102"/>
        <source>Tournament leader.</source>
        <translation>Лидер в турнира.</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="107"/>
        <source>Probability that %1 is stronger than the leader (%2), estimated from all played games.</source>
        <translation>Вероятност %1 да е по-силен от лидера (%2), оценена от всички изиграни игри.</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="113"/>
        <source>Standings</source>
        <translation>Класиране</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="114"/>
        <source>Ranking: points, then wins, then performance. Perf is relative to the field; ±95% is its confidence interval.</source>
        <translation>Класиране: точки, после победи, после представяне. Перф. е спрямо полето; ±95% е доверителният интервал.</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="167"/>
        <source>%1 vs %2
Score: %3/%4 (%5%)
+%6 =%7 −%8
LOS: %9%</source>
        <translation>%1 срещу %2
Точки: %3/%4 (%5%)
+%6 =%7 −%8
LOS: %9%</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="182"/>
        <source>Head-to-head</source>
        <translation>Директни срещи</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="183"/>
        <source>Rows score against columns (score/games). Hover a cell for wins, draws, losses and the likelihood of superiority.</source>
        <translation>Редовете се оценяват срещу колоните (точки/игри). Задръж върху клетка за победи, ремита, загуби и вероятност за превъзходство.</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="190"/>
        <source>Opening</source>
        <translation>Дебют</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="190"/>
        <source>Games</source>
        <translation>Игри</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="190"/>
        <source>White</source>
        <translation>Бели</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="191"/>
        <source>Draws</source>
        <translation>Ремита</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="191"/>
        <source>Black</source>
        <translation>Черни</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="191"/>
        <source>White score</source>
        <translation>Точки за белите</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="208"/>
        <source>Openings</source>
        <translation>Дебюти</translation>
    </message>
    <message>
        <location filename="../gui/tournamentstats.cpp" line="209"/>
        <source>Openings are recognised from the built-in ECO table during the first 24 plies. White score counts a draw as 50%.</source>
        <translation>Дебютите се разпознават по вградената ECO таблица през първите 24 полухода. Точките за белите броят ремито като 50%.</translation>
    </message>
</context>
<context>
    <name>arena::UpdateChecker</name>
    <message>
        <location filename="../gui/updatechecker.cpp" line="78"/>
        <source>HTTP %1: %2</source>
        <translation>HTTP %1: %2</translation>
    </message>
    <message>
        <location filename="../gui/updatechecker.cpp" line="86"/>
        <source>Unexpected response from GitHub.</source>
        <translation>Неочакван отговор от GitHub.</translation>
    </message>
    <message>
        <location filename="../gui/updatechecker.cpp" line="94"/>
        <source>The latest release has no version tag.</source>
        <translation>Последната версия няма таг с номер.</translation>
    </message>
</context>
</TS>
