<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS []>
<TS version="2.1" language="ru_RU">
  <context>
    <name>Agent</name>
    <message>
      <location filename="../src/agent.cpp" line="689" />
      <location filename="../src/agent.cpp" line="904" />
      <location filename="../src/agent.cpp" line="1215" />
      <location filename="../src/agent.cpp" line="1245" />
      <location filename="../src/agent.cpp" line="1302" />
      <location filename="../src/agent.cpp" line="1361" />
      <location filename="../src/agent.cpp" line="2113" />
      <source>The language model client is not set.</source>
      <translation>Клиент языковой модели не задан.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="916" />
      <source>The function call limit has been reset (%1). Continuing.</source>
      <translation>Лимит вызовов функций сброшен (%1). Продолжаю работу.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="922" />
      <source>The function call budget is exhausted (%1). Finishing.</source>
      <translation>Бюджет вызовов функций исчерпан (%1). Завершаю работу.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="939" />
      <source>The dialog with the model was forcibly interrupted: the function call limit was exhausted (%1), the user chose to finish. The task was not completed by the model.</source>
      <translation>Диалог с моделью был принудительно прерван: лимит вызовов функций исчерпан (%1), пользователь выбрал завершение. Задача не была выполнена моделью.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1210" />
      <location filename="../src/agent.cpp" line="1240" />
      <location filename="../src/agent.cpp" line="1297" />
      <location filename="../src/agent.cpp" line="1356" />
      <source>The agent is busy with a previous request.</source>
      <translation>Агент занят предыдущим запросом.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1344" />
      <source>New task from the parent: collapsing previous work into a summary…</source>
      <translation>Новая задача от родителя: сворачиваю предыдущую работу в сводку…</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1386" />
      <source>stopped by the user</source>
      <translation>остановлено пользователем</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1393" />
      <source>The dialog with the model was forcibly interrupted: %1. The task was not completed by the model.</source>
      <translation>Диалог с моделью прерван принудительно: %1. Задача не выполнена моделью.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1395" />
      <source>The dialog with the model was interrupted: %1.
Continue working or finish the task?</source>
      <translation>Диалог с моделью прерван: %1.
Продолжить работу или завершить задачу?</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1474" />
      <source>Model response</source>
      <translation>Ответ модели</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1490" />
      <source>the model returned an empty summary</source>
      <translation>модель вернула пустую сводку</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1556" />
      <source>Fixing the function call history and retrying the request.</source>
      <translation>Исправляю историю вызовов функций и повторяю запрос.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1567" />
      <source>The context window is full. Compacting the history and retrying the request without losing the gist of the conversation.</source>
      <translation>Окно контекста заполнено. Сжимаю историю и повторяю запрос, не теряя суть разговора.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1723" />
      <source>Nothing to compact: the history fits in the context window.</source>
      <translation>Сжимать нечего: история укладывается в окно контекста.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1741" />
      <source>Compacting the previous part of the conversation with the model (%1 chunks)…</source>
      <translation>Сжимаю предыдущую часть беседы силами модели (%1 порций)…</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1745" />
      <source>Compacting the previous part of the conversation with the model…</source>
      <translation>Сжимаю предыдущую часть беседы силами модели…</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1755" />
      <source>the model client is not set</source>
      <translation>клиент модели не задан</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1776" />
      <source>Summary request</source>
      <translation>Запрос сводки</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1803" />
      <source>Failed to compact the history through the model (%1); kept a text excerpt instead.</source>
      <translation>Не удалось сжать историю через модель (%1); сохранена выжимка по тексту.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1832" />
      <source>Context compacted: the model receives the task statement, a summary of the previous work and the last messages.</source>
      <translation>Контекст сжат: модель получает постановку задачи, краткое изложение предыдущей работы и последние сообщения.</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="2167" />
      <source>Request</source>
      <translation>Запрос</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="2450" />
      <source>The function call limit is exhausted (%1). Waiting for a decision.</source>
      <translation>Лимит вызовов функций исчерпан (%1). Ожидаю решение.</translation>
    </message>
    <message>
      <source>the model returned an empty reply</source>
      <translation>модель вернула пустой ответ</translation>
    </message>
    <message>
      <source>the model stopped without calling finish_task/complete_task</source>
      <translation>модель остановилась, не вызвав finish_task/complete_task</translation>
    </message>
    <message>
      <source>The request cycle is ending without a finish_task/complete_task call, so the task is not reported as finished.
Reason: %1</source>
      <translation>Цикл запросов завершается без вызова finish_task/complete_task, поэтому задача не отмечена как выполненная.
Причина: %1</translation>
    </message>
  </context>
  <context>
    <name>AppSettings</name>
    <message>
      <location filename="../src/appsettings.cpp" line="3164" />
      <source>No model profile selected.</source>
      <translation>Не выбран профиль модели.</translation>
    </message>
    <message>
      <location filename="../src/appsettings.cpp" line="3204" />
      <source>Preset not found.</source>
      <translation>Пресет не найден.</translation>
    </message>
    <message>
      <location filename="../src/appsettings.cpp" line="2360" />
      <source>Tool call statistics</source>
      <translation>Статистика вызовов инструментов</translation>
    </message>
    <message>
      <location filename="../src/appsettings.cpp" line="2362" />
      <source>Total calls: %1</source>
      <translation>Всего вызовов: %1</translation>
    </message>
  </context>
  <context>
    <name>BalanceDialog</name>
    <message>
      <location filename="../src/balancedialog.cpp" line="29" />
      <source>Balance</source>
      <translation>Баланс</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="34" />
      <source>Profile</source>
      <translation>Профиль</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="34" />
      <source>Balance / status</source>
      <translation>Баланс / статус</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="43" />
      <source>Refresh</source>
      <translation>Обновить</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="48" />
      <source>Close</source>
      <translation>Закрыть</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="54" />
      <source>Balance by model profiles:</source>
      <translation>Баланс по профилям моделей:</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="215" />
      <source>HTML response (needs the balance API, not the dashboard page). For DashScope/Qwen: /api/v1/quotas</source>
      <translation>Ответ в HTML (нужен API баланса, а не страница личного кабинета). Для DashScope/Qwen: /api/v1/quotas</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="221" />
      <source>response is not JSON: %1 (%2)</source>
      <translation>ответ не JSON: %1 (%2)</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="255" />
      <source>no value in JSON at path «%1»</source>
      <translation>в JSON нет значения по пути «%1»</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="328" />
      <source>could not recognize the balance in the API response (set the balance JSON path in the profile)</source>
      <translation>не удалось распознать баланс в ответе API (укажите JSON-путь баланса в профиле)</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="353" />
      <source>(no profiles)</source>
      <translation>(нет профилей)</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="354" />
      <source>Add a profile in the settings</source>
      <translation>Добавьте профиль в настройках</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="365" />
      <source>—</source>
      <translation>—</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="419" />
      <source>balance URL is not set in the profile</source>
      <translation>URL баланса не задан в профиле</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="426" />
      <source>API token is not set</source>
      <translation>не задан токен API</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="434" />
      <source>API address (base URL) is not set</source>
      <translation>не задан адрес API (base URL)</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="442" />
      <source>could not build the request URL</source>
      <translation>не удалось собрать URL запроса</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="446" />
      <source>requesting…</source>
      <translation>запрос…</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="472" />
      <source>network error: %1</source>
      <translation>сетевая ошибка: %1</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="482" />
      <source>HTTP %1</source>
      <translation>HTTP %1</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="486" />
      <source>HTTP %1: %2</source>
      <translation>HTTP %1: %2</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="497" />
      <source>balance not found in the response</source>
      <translation>баланс не найден в ответе</translation>
    </message>
  </context>
  <context>
    <name>ChatMessageFrame</name>
    <message>
      <location filename="../src/conversationwidget.cpp" line="445" />
      <location filename="../src/conversationwidget.cpp" line="479" />
      <source>Collapse / expand</source>
      <translation>Свернуть / развернуть</translation>
    </message>
  </context>
  <context>
    <name>ChatSession</name>
    <message>
      <location filename="../src/chatsession.cpp" line="103" />
      <source>Work stopped: the function call limit is exhausted.</source>
      <translation>Работа остановлена: лимит вызовов функций исчерпан.</translation>
    </message>
    <message>
      <location filename="../src/chatsession.cpp" line="141" />
      <source>the task was finished by the user</source>
      <translation>задачу завершил пользователь</translation>
    </message>
  </context>
  <context>
    <name>ChatTextView</name>
    <message>
      <location filename="../src/conversationwidget.cpp" line="230" />
      <source>Open</source>
      <translation>Открыть</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="232" />
      <location filename="../src/conversationwidget.cpp" line="329" />
      <source>Location</source>
      <translation>Расположение</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="235" />
      <location filename="../src/conversationwidget.cpp" line="332" />
      <source>Copy path</source>
      <translation>Копировать путь</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="237" />
      <source>Copy</source>
      <translation>Копировать</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="327" />
      <source>Open file</source>
      <translation>Открыть файл</translation>
    </message>
  </context>
  <context>
    <name>ComposerInput</name>
    <message>
      <source>Off</source>
      <translation>Выкл</translation>
    </message>
    <message>
      <source>Low</source>
      <translation>Низкий</translation>
    </message>
    <message>
      <source>Medium</source>
      <translation>Средний</translation>
    </message>
    <message>
      <source>High</source>
      <translation>Высокий</translation>
    </message>
    <message>
      <source>Max</source>
      <translation>Максимум</translation>
    </message>
    <message>
      <source>Thinking level: %1</source>
      <translation>Уровень мышления: %1</translation>
    </message>
    <message>
      <source>This model does not support thinking level control</source>
      <translation>Эта модель не поддерживает управление уровнем мышления</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="472" />
      <source>Attach file</source>
      <translation>Прикрепить файл</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="475" />
      <source>Create schema</source>
      <translation>Создать схему</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="476" />
      <source>Build the required command schema and insert it at the start of the request</source>
      <translation>Построить нужную схему команд и вставить её в начало запроса</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="479" />
      <location filename="../src/composerinput.cpp" line="602" />
      <source>Current branch</source>
      <translation>Текущая ветка</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="484" />
      <source>Actions</source>
      <translation>Действия</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="485" />
      <source>Commit…</source>
      <translation>Зафиксировать…</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="486" />
      <source>Push</source>
      <translation>Отправить</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="487" />
      <source>Pull</source>
      <translation>Получить</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="488" />
      <source>Create branch…</source>
      <translation>Создать ветку…</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="489" />
      <source>Switch branch…</source>
      <translation>Переключить ветку…</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="492" />
      <source>Repository actions</source>
      <translation>Действия с репозиторием</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="496" />
      <source>Auto-approve</source>
      <translation>Автоподтверждение</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="497" />
      <source>Approve confirmation requests from models without asking</source>
      <translation>Одобрять запросы подтверждения от моделей без вопроса</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="501" />
      <source>Reasoning</source>
      <translation>Рассуждение</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="502" />
      <source>The model reasons first, then answers. On Grok 4.5 and newer, reasoning cannot be turned off: unchecking sets the lowest depth.</source>
      <translation>Модель сначала рассуждает, потом отвечает. На Grok 4.5 и новее рассуждение не отключается: снятие галочки включает минимальную глубину.</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="506" />
      <source>Stop</source>
      <translation>Стоп</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="507" />
      <source>Stop work in all chats</source>
      <translation>Остановить работу во всех чатах</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="512" />
      <location filename="../src/composerinput.cpp" line="513" />
      <source>Send</source>
      <translation>Отправить</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="523" />
      <source>Auto</source>
      <translation>Авто</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="930" />
      <source>Failed to save the clipboard attachment.</source>
      <translation>Не удалось сохранить вложение из буфера.</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="943" />
      <source>The screenshot and the long text were attached as files.</source>
      <translation>Снимок и длинный текст прикреплены файлами.</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="945" />
      <source>The clipboard screenshot was attached.</source>
      <translation>Снимок из буфера прикреплён.</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="947" />
      <source>The long text was attached as a file.</source>
      <translation>Длинный текст прикреплён файлом.</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="1181" />
      <source>Stop voice input</source>
      <translation>Остановить голосовой ввод</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="1181" />
      <location filename="../src/composerinput.cpp" line="1182" />
      <location filename="../src/composerinput.cpp" line="1212" />
      <location filename="../src/composerinput.cpp" line="1233" />
      <source>Voice input</source>
      <translation>Голосовой ввод</translation>
    </message>
    <message>
      <source>Request with attachments</source>
      <translation>Запрос с вложениями</translation>
    </message>
    <message>
      <source>%1 files</source>
      <translation>файлов: %1</translation>
    </message>
  </context>
  <context>
    <name>ConversationWidget</name>
    <message>
      <location filename="../src/conversationwidget.cpp" line="862" />
      <location filename="../src/conversationwidget.cpp" line="971" />
      <source>Message…  Enter — send, Shift+Enter — new line</source>
      <translation>Сообщение…  Enter — отправить, Shift+Enter — новая строка</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="866" />
      <location filename="../src/conversationwidget.cpp" line="957" />
      <location filename="../src/conversationwidget.cpp" line="987" />
      <location filename="../src/conversationwidget.cpp" line="1460" />
      <source>Send</source>
      <translation>Отправить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="867" />
      <location filename="../src/conversationwidget.cpp" line="960" />
      <source>Auto-approve</source>
      <translation>Автоподтверждение</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="869" />
      <location filename="../src/conversationwidget.cpp" line="962" />
      <source>Approve confirmation requests from models without asking</source>
      <translation>Одобрять запросы подтверждения от моделей без вопроса</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="871" />
      <location filename="../src/conversationwidget.cpp" line="966" />
      <source>Stop</source>
      <translation>Стоп</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="873" />
      <location filename="../src/conversationwidget.cpp" line="967" />
      <source>Stop work in all chats</source>
      <translation>Остановить работу во всех чатах</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="904" />
      <location filename="../src/conversationwidget.cpp" line="983" />
      <location filename="../src/conversationwidget.cpp" line="1455" />
      <source>Console input…</source>
      <translation>Ввод для консоли…</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="908" />
      <location filename="../src/conversationwidget.cpp" line="973" />
      <location filename="../src/conversationwidget.cpp" line="1417" />
      <source>Allow</source>
      <translation>Разрешить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="909" />
      <location filename="../src/conversationwidget.cpp" line="976" />
      <location filename="../src/conversationwidget.cpp" line="1421" />
      <location filename="../src/conversationwidget.cpp" line="1507" />
      <source>Always</source>
      <translation>Всегда</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="910" />
      <location filename="../src/conversationwidget.cpp" line="977" />
      <source>Allow this program across the whole app, while the paths and action stay inside the project directory</source>
      <translation>Разрешить эту программу во всём приложении, пока пути и действие остаются внутри каталога проекта</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="912" />
      <location filename="../src/conversationwidget.cpp" line="981" />
      <location filename="../src/conversationwidget.cpp" line="1424" />
      <source>Deny</source>
      <translation>Отклонить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="952" />
      <source>Report to parent</source>
      <translation>Отчёт родителю</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="953" />
      <source>Interrupt work and immediately send the current report to the parent.</source>
      <translation>Прервать работу и сразу отправить текущий отчёт родителю.</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="989" />
      <location filename="../src/conversationwidget.cpp" line="1464" />
      <source>Skip</source>
      <translation>Пропустить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1253" />
      <source>You</source>
      <translation>Вы</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1262" />
      <source>Assistant</source>
      <translation>Ассистент</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1277" />
      <location filename="../src/conversationwidget.cpp" line="1320" />
      <source>Task</source>
      <translation>Задание</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1279" />
      <location filename="../src/conversationwidget.cpp" line="1323" />
      <source>Clarification</source>
      <translation>Уточнение</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1281" />
      <location filename="../src/conversationwidget.cpp" line="1326" />
      <source>Group</source>
      <translation>Группа</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1287" />
      <location filename="../src/conversationwidget.cpp" line="1334" />
      <source>Function</source>
      <translation>Функция</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1289" />
      <location filename="../src/conversationwidget.cpp" line="1331" />
      <source>Function (error)</source>
      <translation>Функция (ошибка)</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1291" />
      <location filename="../src/conversationwidget.cpp" line="1338" />
      <source>Note</source>
      <translation>Заметка</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1293" />
      <location filename="../src/conversationwidget.cpp" line="1341" />
      <source>Context</source>
      <translation>Контекст</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1295" />
      <location filename="../src/conversationwidget.cpp" line="1344" />
      <source>Error</source>
      <translation>Ошибка</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1415" />
      <source>Allow this action?
%1</source>
      <translation>Разрешить это действие?
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1451" />
      <source>The command is waiting for console input:
%1</source>
      <translation>Команда ждёт ввода в консоли:
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1475" />
      <source>Clarification:
%1</source>
      <translation>Уточнение:
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1479" />
      <source>Answer…</source>
      <translation>Ответ…</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1484" />
      <source>Answer</source>
      <translation>Ответить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1488" />
      <source>Cancel</source>
      <translation>Отмена</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1500" />
      <source>Work was interrupted. You can continue or finish this worker.
%1</source>
      <translation>Работа прервана. Можно продолжить или завершить этого воркера.
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1503" />
      <location filename="../src/conversationwidget.cpp" line="1567" />
      <source>Continue</source>
      <translation>Продолжить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1510" />
      <location filename="../src/conversationwidget.cpp" line="1533" />
      <location filename="../src/conversationwidget.cpp" line="1571" />
      <source>Finish</source>
      <translation>Завершить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1525" />
      <source>Function call budget exhausted (%1).
Reset the limits and continue or finish?</source>
      <translation>Лимит вызовов функций исчерпан (%1).
Сбросить лимиты и продолжить или завершить?</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1529" />
      <location filename="../src/conversationwidget.cpp" line="1548" />
      <source>Reset limits</source>
      <translation>Сбросить лимиты</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1552" />
      <source>Forbid</source>
      <translation>Запретить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1985" />
      <location filename="../src/conversationwidget.cpp" line="2116" />
      <location filename="../src/conversationwidget.cpp" line="2484" />
      <source>Waiting for model response</source>
      <translation>Ожидание ответа модели</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2048" />
      <source>%1 min %2 s</source>
      <translation>%1 мин %2 с</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2050" />
      <source>%1 s</source>
      <translation>%1 с</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2114" />
      <source>Compressing context</source>
      <translation>Сжатие контекста</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2195" />
      <source>Your turn in the discussion</source>
      <translation>Ваш ход в обсуждении</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2197" />
      <source>A vote is required</source>
      <translation>Нужно проголосовать</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2199" />
      <source>The group reached a decision</source>
      <translation>Группа пришла к решению</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2202" />
      <source>Waiting for a turn</source>
      <translation>Ожидание хода</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2378" />
      <source>Running function %1</source>
      <translation>Выполняется функция %1</translation>
    </message>
    <message>
      <source>Child worker answer</source>
      <translation>Ответ дочернего воркера</translation>
    </message>
    <message>
      <source>Forwarded context between workers</source>
      <translation>Пересылаемый контекст между воркерами</translation>
    </message>
  </context>
  <context>
    <name>DeepSeekClient</name>
    <message>
      <location filename="../src/deepseekclient.cpp" line="41" />
      <source>No DeepSeek API key set.</source>
      <translation>Не задан API-ключ DeepSeek.</translation>
    </message>
    <message>
      <location filename="../src/deepseekclient.cpp" line="50" />
      <source>HTTP 402: no funds on the DeepSeek account. Top up your balance: https://platform.deepseek.com/top_up</source>
      <translation>HTTP 402: на счёте DeepSeek нет средств. Пополните баланс: https://platform.deepseek.com/top_up</translation>
    </message>
    <message>
      <location filename="../src/deepseekclient.cpp" line="55" />
      <source>HTTP %1: the DeepSeek server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1: сервер DeepSeek временно недоступен, повторите позже.</translation>
    </message>
  </context>
  <context>
    <name>GraphThumb</name>
    <message>
      <location filename="../src/graphthumb.cpp" line="19" />
      <source>Open worker graph</source>
      <translation>Открыть схему воркеров</translation>
    </message>
    <message>
      <location filename="../src/graphthumb.cpp" line="53" />
      <source>Graph</source>
      <translation>Схема</translation>
    </message>
  </context>
  <context>
    <name>GroqClient</name>
    <message>
      <location filename="../src/groqclient.cpp" line="51" />
      <source>No Groq API key set. Create a key: https://console.groq.com/keys</source>
      <translation>Не задан API-ключ Groq. Создайте ключ: https://console.groq.com/keys</translation>
    </message>
    <message>
      <location filename="../src/groqclient.cpp" line="60" />
      <source>HTTP 429: Groq limit reached, wait and retry. Limits: https://console.groq.com/settings/limits</source>
      <translation>HTTP 429: достигнут лимит Groq, подождите и повторите. Лимиты: https://console.groq.com/settings/limits</translation>
    </message>
    <message>
      <location filename="../src/groqclient.cpp" line="65" />
      <source>HTTP %1: the Groq server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1: сервер Groq временно недоступен, повторите позже.</translation>
    </message>
  </context>
  <context>
    <name>JournalWidget</name>
    <message>
      <location filename="../src/journalwidget.cpp" line="280" />
      <location filename="../src/journalwidget.cpp" line="1037" />
      <location filename="../src/journalwidget.cpp" line="1052" />
      <location filename="../src/journalwidget.cpp" line="1054" />
      <location filename="../src/journalwidget.cpp" line="1070" />
      <source>Thinking . . .</source>
      <translation>Думаю . . .</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="322" />
      <location filename="../src/journalwidget.cpp" line="841" />
      <location filename="../src/journalwidget.cpp" line="910" />
      <source>Chat</source>
      <translation>Чат</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="404" />
      <source>reading file</source>
      <translation>чтение файла</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="406" />
      <source>writing file</source>
      <translation>запись файла</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="408" />
      <source>replacing in file</source>
      <translation>замена в файле</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="410" />
      <source>file</source>
      <translation>файл</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="412" />
      <source>listing directory</source>
      <translation>обзор каталога</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="414" />
      <source>searching the project</source>
      <translation>поиск в проекте</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="416" />
      <source>searching in files</source>
      <translation>поиск в файлах</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="418" />
      <source>web search</source>
      <translation>поиск в сети</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="420" />
      <source>reading page</source>
      <translation>чтение страницы</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="422" />
      <source>PDF text</source>
      <translation>текст PDF</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="424" />
      <source>PDF page image</source>
      <translation>картинка страницы PDF</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="426" />
      <source>command</source>
      <translation>команда</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="428" />
      <source>completing task</source>
      <translation>завершение задачи</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="430" />
      <source>plan</source>
      <translation>план</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="432" />
      <source>Clarification</source>
      <translation>Уточнение</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="434" />
      <source>listing tools</source>
      <translation>список инструментов</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="436" />
      <source>listing workers</source>
      <translation>список воркеров</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="439" />
      <source>delegation</source>
      <translation>поручение</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="441" />
      <source>group message</source>
      <translation>реплика в группе</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="443" />
      <source>Function</source>
      <translation>Функция</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="587" />
      <source>Turn in the group discussion</source>
      <translation>Ход в обсуждении группы</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="589" />
      <source>Vote in the group</source>
      <translation>Голосование в группе</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="591" />
      <source>The group reached a decision</source>
      <translation>Группа пришла к решению</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="594" />
      <source>Waiting for a turn in the group</source>
      <translation>Ожидание хода в группе</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="622" />
      <source>Tool: </source>
      <translation>Инструмент: </translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="655" />
      <location filename="../src/journalwidget.cpp" line="658" />
      <source>worker</source>
      <translation>воркер</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="927" />
      <location filename="../src/journalwidget.cpp" line="967" />
      <location filename="../src/journalwidget.cpp" line="1027" />
      <source>User</source>
      <translation>Пользователь</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="929" />
      <source>Group</source>
      <translation>Группа</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="931" />
      <source>Parent</source>
      <translation>Родитель</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="979" />
      <source>Note</source>
      <translation>Заметка</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="996" />
      <source>Error</source>
      <translation>Ошибка</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="1065" />
      <source>Compressing context</source>
      <translation>Сжатие контекста</translation>
    </message>
    <message>
      <source>clarification</source>
      <translation>уточнение</translation>
    </message>
    <message>
      <source>compressing context</source>
      <translation>сжатие контекста</translation>
    </message>
    <message>
      <source>function</source>
      <translation>функция</translation>
    </message>
  </context>
  <context>
    <name>MainWindow</name>
    <message>
      <location filename="../src/mainwindow.cpp" line="777" />
      <location filename="../src/mainwindow.cpp" line="831" />
      <location filename="../src/mainwindow.cpp" line="956" />
      <location filename="../src/mainwindow.cpp" line="6321" />
      <location filename="../src/mainwindow.cpp" line="6914" />
      <source>Open or create a project</source>
      <translation>Откройте или создайте проект</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="801" />
      <location filename="../src/mainwindow.cpp" line="5633" />
      <location filename="../src/mainwindow.cpp" line="5650" />
      <source>Saving…</source>
      <translation>Сохранение…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="834" />
      <source>Loading project</source>
      <translation>Загрузка проекта</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="839" />
      <location filename="../src/mainwindow.cpp" line="1765" />
      <source>Done</source>
      <translation>Готово</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="901" />
      <location filename="../src/mainwindow.cpp" line="977" />
      <location filename="../src/mainwindow.cpp" line="4197" />
      <location filename="../src/mainwindow.cpp" line="4899" />
      <location filename="../src/mainwindow.cpp" line="5010" />
      <location filename="../src/mainwindow.cpp" line="5072" />
      <source>Clear all</source>
      <translation>Очистить всё</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="902" />
      <source>Clear the project to a freshly created state?
Chats, workers, session log, knowledge base, token statistics, and project settings in ___project___
will be deleted (presets and permissions will be taken again
from the program settings). The working folder sources and
API keys will not change.</source>
      <translation>Очистить проект до состояния только что созданного?
Чаты, воркеры, журнал сессии, база знаний, статистика токенов и настройки проекта в ___project___
будут удалены (пресеты и разрешения будут снова взяты
из настроек программы). Исходники рабочей папки и
API-ключи не изменятся.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="910" />
      <source>Clear</source>
      <translation>Очистить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="911" />
      <location filename="../src/mainwindow.cpp" line="1343" />
      <location filename="../src/mainwindow.cpp" line="1425" />
      <location filename="../src/mainwindow.cpp" line="1808" />
      <location filename="../src/mainwindow.cpp" line="1821" />
      <location filename="../src/mainwindow.cpp" line="2529" />
      <location filename="../src/mainwindow.cpp" line="2553" />
      <location filename="../src/mainwindow.cpp" line="7262" />
      <location filename="../src/mainwindow.cpp" line="7314" />
      <location filename="../src/mainwindow.cpp" line="7421" />
      <location filename="../src/mainwindow.cpp" line="7553" />
      <source>Cancel</source>
      <translation>Отмена</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="978" />
      <source>Could not remove the ___project___ folder.
Close programs that are holding the project files and try again.</source>
      <translation>Не удалось удалить папку ___project___.
Закройте программы, которые держат файлы проекта, и повторите.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="981" />
      <location filename="../src/mainwindow.cpp" line="1247" />
      <location filename="../src/mainwindow.cpp" line="1292" />
      <location filename="../src/mainwindow.cpp" line="1367" />
      <location filename="../src/mainwindow.cpp" line="1383" />
      <location filename="../src/mainwindow.cpp" line="1515" />
      <source>OK</source>
      <translation>ОК</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1021" />
      <source>Project cleared — just like a freshly created one.</source>
      <translation>Проект очищен — как только что созданный.</translation>
    </message>
    <message>
      <source>Project load finished</source>
      <translation>Загрузка проекта завершена</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1159" />
      <source>Opening project</source>
      <translation>Открытие проекта</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4876" />
      <source>File</source>
      <translation>Файл</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1194" />
      <source>File tree</source>
      <translation>Дерево файлов</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1202" />
      <source>Restoring workers</source>
      <translation>Восстановление воркеров</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1211" />
      <location filename="../src/mainwindow.cpp" line="1653" />
      <location filename="../src/mainwindow.cpp" line="2108" />
      <location filename="../src/mainwindow.cpp" line="4209" />
      <location filename="../src/mainwindow.cpp" line="4926" />
      <location filename="../src/mainwindow.cpp" line="5022" />
      <location filename="../src/mainwindow.cpp" line="5087" />
      <location filename="../src/mainwindow.cpp" line="5152" />
      <location filename="../src/mainwindow.cpp" line="6022" />
      <location filename="../src/mainwindow.cpp" line="6024" />
      <location filename="../src/mainwindow.cpp" line="6220" />
      <source>Journal</source>
      <translation>Журнал</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1242" />
      <location filename="../src/mainwindow.cpp" line="1289" />
      <source>Open project</source>
      <translation>Открыть проект</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1243" />
      <source>The project is no longer available:
%1
The folder was deleted or has no ___project___.</source>
      <translation>Проект больше недоступен:
%1
Папка удалена или в ней нет ___project___.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1279" />
      <source>Open project — ___project___ folder</source>
      <translation>Открыть проект — папка ___project___</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1290" />
      <source>Choose the ___project___ folder or a directory that already contains it.</source>
      <translation>Выберите папку ___project___ или каталог, в котором она уже есть.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1333" />
      <source>New directory — where to create</source>
      <translation>Новая директория — где создать</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1339" />
      <location filename="../src/mainwindow.cpp" line="1364" />
      <location filename="../src/mainwindow.cpp" line="1380" />
      <location filename="../src/mainwindow.cpp" line="4879" />
      <location filename="../src/mainwindow.cpp" line="5002" />
      <source>New directory</source>
      <translation>Новая директория</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1340" />
      <source>Folder name:</source>
      <translation>Имя папки:</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1342" />
      <location filename="../src/mainwindow.cpp" line="7467" />
      <source>Create</source>
      <translation>Создать</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1365" />
      <source>Invalid folder name.</source>
      <translation>Недопустимое имя папки.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1381" />
      <source>Failed to create the folder.</source>
      <translation>Не удалось создать папку.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1399" />
      <source>New project — working folder</source>
      <translation>Новый проект — рабочая папка</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1421" />
      <location filename="../src/mainwindow.cpp" line="1511" />
      <location filename="../src/mainwindow.cpp" line="4878" />
      <location filename="../src/mainwindow.cpp" line="5000" />
      <source>New project</source>
      <translation>Новый проект</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1422" />
      <source>This folder already has a project (___project___).
Delete it and start over? Chats and project settings will be lost.</source>
      <translation>В этой папке уже есть проект (___project___).
Удалить его и начать заново? Чаты и настройки проекта будут потеряны.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1424" />
      <location filename="../src/mainwindow.cpp" line="2529" />
      <location filename="../src/mainwindow.cpp" line="2553" />
      <location filename="../src/mainwindow.cpp" line="6352" />
      <source>Delete</source>
      <translation>Удалить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1457" />
      <source>Stopping workers before switching projects…</source>
      <translation>Остановка воркеров перед сменой проекта…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1512" />
      <source>Failed to remove the ___project___ folder.
Close programs that hold the project files, then try again.</source>
      <translation>Не удалось удалить папку ___project___.
Закройте программы, которые держат файлы проекта, и повторите.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1675" />
      <location filename="../src/mainwindow.cpp" line="1680" />
      <location filename="../src/mainwindow.cpp" line="2197" />
      <location filename="../src/mainwindow.cpp" line="2258" />
      <source>User</source>
      <translation>Пользователь</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1763" />
      <location filename="../src/mainwindow.cpp" line="1764" />
      <source>Request to the model...</source>
      <translation>Готово</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1790" />
      <source>Response tokens: prompt %1, completion %2, total %3</source>
      <translation>Токены ответа: prompt %1, completion %2, всего %3</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1795" />
      <source> (from cache %1)</source>
      <translation> (из кеша %1)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1805" />
      <location filename="../src/mainwindow.cpp" line="1818" />
      <location filename="../src/mainwindow.cpp" line="2989" />
      <location filename="../src/mainwindow.cpp" line="4981" />
      <location filename="../src/mainwindow.cpp" line="5065" />
      <source>Statistics</source>
      <translation>Статистика</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1806" />
      <source>Reset the token, request, and work-time counters of this project?
The overall app statistics will not change.</source>
      <translation>Сбросить счётчики токенов, запросов и рабочего времени этого проекта?
Общая статистика программы не изменится.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1808" />
      <location filename="../src/mainwindow.cpp" line="1821" />
      <source>Reset</source>
      <translation>Сбросить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1819" />
      <source>Reset the overall statistics across all projects, including work time?
The counters of the open project will not change.</source>
      <translation>Сбросить общую статистику по всем проектам, включая рабочее время?
Счётчики открытого проекта не изменятся.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1838" />
      <source>Project statistics reset</source>
      <translation>Статистика проекта обнулена</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1841" />
      <source>Project: %1 requests, prompt %2, completion %3, total %4</source>
      <translation>Проект: запросов %1, prompt %2, completion %3, всего %4</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1851" />
      <source>Overall statistics reset</source>
      <translation>Общая статистика обнулена</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1854" />
      <source>Total: %1 requests, prompt %2, completion %3, total %4</source>
      <translation>Всего: запросов %1, prompt %2, completion %3, всего %4</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2020" />
      <source>Continue</source>
      <translation>Продолжить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2116" />
      <source>Chat</source>
      <translation>Чат</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2121" />
      <source>Tool: %1</source>
      <translation>Инструмент: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2122" />
      <source>Tool</source>
      <translation>Инструмент</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2127" />
      <location filename="../src/mainwindow.cpp" line="4201" />
      <location filename="../src/mainwindow.cpp" line="4920" />
      <location filename="../src/mainwindow.cpp" line="5018" />
      <location filename="../src/mainwindow.cpp" line="5077" />
      <source>Main chat</source>
      <translation>Главный чат</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2129" />
      <source>Executor</source>
      <translation>Исполнитель</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2131" />
      <source> · interlocutor</source>
      <translation> · собеседник</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2133" />
      <source> · group leader</source>
      <translation> · главный группы</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2175" />
      <source>Waiting for child workers</source>
      <translation>Ожидание дочерних воркеров</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2178" />
      <source>Waiting for user permission</source>
      <translation>Ожидание разрешения пользователя</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2181" />
      <source>Waiting for user decision</source>
      <translation>Ожидание решения пользователя</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2184" />
      <source>Queued: all worker slots are busy</source>
      <translation>В очереди: заняты все слоты воркеров</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2193" />
      <location filename="../src/mainwindow.cpp" line="5138" />
      <source>You</source>
      <translation>Вы</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2263" />
      <source>Created</source>
      <translation>Создан</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2264" />
      <source>New worker</source>
      <translation>Новый воркер</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2454" />
      <source>Worker stopped: %1</source>
      <translation>Воркер остановлен: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2466" />
      <source>Report sent to parent: %1</source>
      <translation>Отчёт отправлен родителю: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2482" />
      <source>Model profile not found</source>
      <translation>Профиль модели не найден</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2512" />
      <source>Model profile: %1 → %2 (%3)</source>
      <translation>Профиль модели: %1 → %2 (%3)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2524" />
      <source>Delete tool "%1"?</source>
      <translation>Удалить инструмент "%1"?</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2526" />
      <source>

The tool is currently busy or has a queue: waiting workers will be rejected.</source>
      <translation>

Инструмент сейчас занят или у него есть очередь: ожидающие воркеры будут отклонены.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2528" />
      <source>Delete tool</source>
      <translation>Удалить инструмент</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2533" />
      <location filename="../src/mainwindow.cpp" line="2564" />
      <source>Deleted</source>
      <translation>Удалён</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2534" />
      <source>Tool deleted by the user</source>
      <translation>Инструмент удалён пользователем</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2549" />
      <source>Remove worker "%1" from the graph?
Child workers will be removed and the chat will close.</source>
      <translation>Удалить воркера «%1» из графа?
Дочерние воркеры будут удалены, а чат закроется.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2552" />
      <source>Delete worker</source>
      <translation>Удалить воркера</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2565" />
      <source>Worker removed from the graph by the user</source>
      <translation>Исполнитель убран из графа пользователем</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2583" />
      <source>Confirmation request</source>
      <translation>Запрос подтверждения</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2621" />
      <source>Clarification</source>
      <translation>Уточнение</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2621" />
      <source>Command waiting for input</source>
      <translation>Команда ожидает ввода</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2648" />
      <source>Subtree budget</source>
      <translation>Бюджет поддерева</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2683" />
      <source>Function budget</source>
      <translation>Исчерпан лимит вызовов функций. Нужно решение.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2684" />
      <source>Function call limit exhausted. A decision is needed.</source>
      <translation>Лимит вызовов функций исчерпан. Требуется решение.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2759" />
      <location filename="../src/mainwindow.cpp" line="4205" />
      <location filename="../src/mainwindow.cpp" line="4277" />
      <location filename="../src/mainwindow.cpp" line="4282" />
      <location filename="../src/mainwindow.cpp" line="4923" />
      <location filename="../src/mainwindow.cpp" line="5020" />
      <location filename="../src/mainwindow.cpp" line="5082" />
      <location filename="../src/mainwindow.cpp" line="5115" />
      <location filename="../src/mainwindow.cpp" line="5159" />
      <location filename="../src/mainwindow.cpp" line="5163" />
      <location filename="../src/mainwindow.cpp" line="6030" />
      <location filename="../src/mainwindow.cpp" line="6032" />
      <source>Team</source>
      <translation>Команда</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2775" />
      <location filename="../src/mainwindow.cpp" line="4909" />
      <location filename="../src/mainwindow.cpp" line="5039" />
      <location filename="../src/mainwindow.cpp" line="5121" />
      <location filename="../src/mainwindow.cpp" line="6038" />
      <location filename="../src/mainwindow.cpp" line="6040" />
      <source>Settings</source>
      <translation>Настройки</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2786" />
      <location filename="../src/mainwindow.cpp" line="6046" />
      <location filename="../src/mainwindow.cpp" line="6048" />
      <source>Project settings</source>
      <translation>Настройки проекта</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2998" />
      <source>Total</source>
      <translation>Всего</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3003" />
      <location filename="../src/mainwindow.cpp" line="3020" />
      <source>Work time</source>
      <translation>Время работы</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3009" />
      <source>Current project</source>
      <translation>Текущий проект</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3021" />
      <source>Files changed</source>
      <translation>Изменено файлов</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3022" />
      <source>Lines added</source>
      <translation>Добавлено строк</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3023" />
      <source>Lines removed</source>
      <translation>Удалено строк</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3024" />
      <source>Open chats</source>
      <translation>Открыть чаты</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3025" />
      <source>Workers</source>
      <translation>Воркеры</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3026" />
      <source>Programs in "always"</source>
      <translation>Программы в режиме "всегда"</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3040" />
      <source>No project open</source>
      <translation>Проект не открыт</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3065" />
      <location filename="../src/mainwindow.cpp" line="4376" />
      <location filename="../src/mainwindow.cpp" line="4477" />
      <location filename="../src/mainwindow.cpp" line="7228" />
      <location filename="../src/mainwindow.cpp" line="7390" />
      <location filename="../src/mainwindow.cpp" line="7474" />
      <location filename="../src/mainwindow.cpp" line="7521" />
      <location filename="../src/windowchrome.cpp" line="406" />
      <location filename="../src/windowchrome.cpp" line="992" />
      <source>Close</source>
      <translation>Закрыть</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3066" />
      <source>Reset project</source>
      <translation>Сбросить проект</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3068" />
      <source>Reset overall</source>
      <translation>Обнулить общую</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3232" />
      <source>File is not suitable as a reference for this model: %1</source>
      <translation>Файл не подходит как референс для этой модели: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3300" />
      <source>Image too large for inline: %1 — path only.</source>
      <translation>Картинка слишком большая для inline: %1 — только путь.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3333" />
      <source>Audio too large for inline: %1 — path only.</source>
      <translation>Аудио слишком большое для inline: %1 — только путь.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3466" />
      <source>Analyze the attached audio and complete the task.</source>
      <translation>Проанализируй прикреплённое аудио и выполни задачу.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3469" />
      <source>Analyze the attached image and complete the task.</source>
      <translation>Проанализируй прикреплённое изображение и выполни задачу.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3471" />
      <source>Consider the contents of the attached files and complete the task.</source>
      <translation>Учти содержимое прикреплённых файлов и выполни задачу.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3519" />
      <source>This model does not accept reference files.</source>
      <translation>Эта модель не принимает референсные файлы.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3523" />
      <location filename="../src/mainwindow.cpp" line="3534" />
      <source>Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp)</source>
      <translation>Изображения (*.png *.jpg *.jpeg *.webp *.gif *.bmp)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3525" />
      <location filename="../src/mainwindow.cpp" line="3537" />
      <source>Audio (*.wav *.mp3 *.m4a *.ogg *.flac *.aac *.webm)</source>
      <translation>Аудио (*.wav *.mp3 *.m4a *.ogg *.flac *.aac *.webm)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3527" />
      <location filename="../src/mainwindow.cpp" line="3539" />
      <source>Video (*.mp4 *.webm *.mov *.mkv *.avi)</source>
      <translation>Видео (*.mp4 *.webm *.mov *.mkv *.avi)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3540" />
      <location filename="../src/mainwindow.cpp" line="3543" />
      <source>All files (*.*)</source>
      <translation>Все файлы (*.*)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3547" />
      <source>Attach files</source>
      <translation>Прикрепить файлы</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3609" />
      <location filename="../src/mainwindow.cpp" line="3668" />
      <location filename="../src/mainwindow.cpp" line="3760" />
      <location filename="../src/mainwindow.cpp" line="3834" />
      <location filename="../src/mainwindow.cpp" line="3887" />
      <location filename="../src/mainwindow.cpp" line="3957" />
      <location filename="../src/mainwindow.cpp" line="4067" />
      <source>No project is open.</source>
      <translation>Проект не открыт.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3619" />
      <location filename="../src/mainwindow.cpp" line="3628" />
      <location filename="../src/mainwindow.cpp" line="3770" />
      <location filename="../src/mainwindow.cpp" line="3844" />
      <location filename="../src/mainwindow.cpp" line="3897" />
      <location filename="../src/mainwindow.cpp" line="3967" />
      <source>File not found: %1</source>
      <translation>Файл не найден: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3633" />
      <source>Failed to open file: %1</source>
      <translation>Не удалось открыть файл: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3778" />
      <location filename="../src/mainwindow.cpp" line="3852" />
      <location filename="../src/mainwindow.cpp" line="3905" />
      <location filename="../src/mainwindow.cpp" line="3975" />
      <source>Failed to read %1: %2</source>
      <translation>Не удалось прочитать %1: %2</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3787" />
      <source>Empty audio file: %1</source>
      <translation>Пустой аудиофайл: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3861" />
      <location filename="../src/mainwindow.cpp" line="3914" />
      <source>Empty file: %1</source>
      <translation>Пустой файл: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3871" />
      <source>Binary file, cannot be embedded as text: %1</source>
      <translation>Бинарный файл, не встраивается как текст: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3984" />
      <source>Empty image: %1</source>
      <translation>Пустое изображение: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4028" />
      <source>Image format is not supported: %1</source>
      <translation>Формат изображения не поддерживается: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4077" />
      <source>Failed to create the project tmp.</source>
      <translation>Не удалось создать tmp проекта.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4093" />
      <source>Failed to copy the file into the project.</source>
      <translation>Не удалось скопировать файл в проект.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4191" />
      <location filename="../src/mainwindow.cpp" line="5104" />
      <source>Panel</source>
      <translation>Панель</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4198" />
      <location filename="../src/mainwindow.cpp" line="5073" />
      <source>Reset the project to a freshly created state: chats, workers, journal, knowledge, and ___project___ settings.</source>
      <translation>Сбросить проект до состояния только что созданного: чаты, исполнители, журнал, знания и настройки ___project___.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4202" />
      <location filename="../src/mainwindow.cpp" line="5078" />
      <source>Open main chat</source>
      <translation>Открыть главный чат</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4206" />
      <location filename="../src/mainwindow.cpp" line="5083" />
      <source>Open command diagram</source>
      <translation>Открыть схему команд</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4210" />
      <location filename="../src/mainwindow.cpp" line="5088" />
      <source>Open the journal: a summary feed of the project's chats (the last 100 entries are kept)</source>
      <translation>Открыть журнал: сводная лента чатов проекта (хранятся последние 100 записей)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4216" />
      <location filename="../src/mainwindow.cpp" line="5092" />
      <source>Previous confirmation</source>
      <translation>Предыдущее подтверждение</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4217" />
      <location filename="../src/mainwindow.cpp" line="5093" />
      <source>Go to the previous confirmation request</source>
      <translation>Перейти к предыдущему запросу подтверждения</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4222" />
      <location filename="../src/mainwindow.cpp" line="5097" />
      <source>Next confirmation</source>
      <translation>Следующее подтверждение</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4223" />
      <location filename="../src/mainwindow.cpp" line="5098" />
      <source>Go to the next confirmation request</source>
      <translation>Перейти к следующему запросу подтверждения</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4251" />
      <source>Message to the main chat…  Enter — send, Shift+Enter — new line</source>
      <translation>Сообщение в главный чат…  Enter — отправить, Shift+Enter — новая строка</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4374" />
      <location filename="../src/mainwindow.cpp" line="4473" />
      <location filename="../src/windowchrome.cpp" line="404" />
      <location filename="../src/windowchrome.cpp" line="980" />
      <source>Minimize window</source>
      <translation>Свернуть окно</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4375" />
      <location filename="../src/mainwindow.cpp" line="4404" />
      <location filename="../src/mainwindow.cpp" line="4474" />
      <location filename="../src/windowchrome.cpp" line="405" />
      <source>Maximize window</source>
      <translation>Развернуть окно</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4404" />
      <location filename="../src/mainwindow.cpp" line="4474" />
      <source>Restore window</source>
      <translation>Восстановить окно</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4882" />
      <location filename="../src/mainwindow.cpp" line="5004" />
      <source>Existing directory</source>
      <translation>Существующая директория</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4886" />
      <location filename="../src/mainwindow.cpp" line="4998" />
      <source>Open…</source>
      <translation>Открыть…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4890" />
      <location filename="../src/mainwindow.cpp" line="5006" />
      <source>Open last project</source>
      <translation>Открыть последний проект</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4893" />
      <location filename="../src/mainwindow.cpp" line="5008" />
      <source>Recent projects</source>
      <translation>Недавние проекты</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4904" />
      <location filename="../src/mainwindow.cpp" line="5012" />
      <source>Balance…</source>
      <translation>Баланс…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4914" />
      <location filename="../src/mainwindow.cpp" line="5014" />
      <source>Exit</source>
      <translation>Выход</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4918" />
      <location filename="../src/mainwindow.cpp" line="5016" />
      <source>Window</source>
      <translation>Окно</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4929" />
      <source>Terminal</source>
      <translation>Терминал</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4932" />
      <location filename="../src/mainwindow.cpp" line="5024" />
      <source>worker</source>
      <translation>воркер</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4933" />
      <location filename="../src/mainwindow.cpp" line="5027" />
      <source>Compress context</source>
      <translation>Сжать контекст</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4935" />
      <location filename="../src/mainwindow.cpp" line="5029" />
      <source>Condense the old history into a short summary, so the conversation can continue within the model window.</source>
      <translation>Сжать старую историю в краткое резюме, чтобы разговор мог продолжиться в пределах окна модели.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4939" />
      <location filename="../src/mainwindow.cpp" line="5034" />
      <source>Abort</source>
      <translation>Прервать</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4941" />
      <location filename="../src/mainwindow.cpp" line="5036" />
      <source>Force-stop this worker, including a stuck command.</source>
      <translation>Принудительно остановить этот воркер, включая зависшую команду.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4944" />
      <source>Report to parent</source>
      <translation>Отчёт родителю</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4946" />
      <source>Abort the work and immediately send the current report to the parent.</source>
      <translation>Прервать работу и сразу отправить родителю текущий отчёт.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4951" />
      <location filename="../src/mainwindow.cpp" line="5041" />
      <source>Project</source>
      <translation>Проект</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4953" />
      <location filename="../src/mainwindow.cpp" line="5043" />
      <source>Create diagram</source>
      <translation>Создать схему</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4957" />
      <location filename="../src/mainwindow.cpp" line="5045" />
      <source>My diagram</source>
      <translation>Моя схема</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4961" />
      <location filename="../src/mainwindow.cpp" line="5047" />
      <location filename="../src/mainwindow.cpp" line="5127" />
      <source>Project settings…</source>
      <translation>Настройки проекта…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4965" />
      <location filename="../src/mainwindow.cpp" line="5049" />
      <location filename="../src/mainwindow.cpp" line="7220" />
      <location filename="../src/mainwindow.cpp" line="7415" />
      <source>Version control</source>
      <translation>Контроль версий</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4966" />
      <location filename="../src/mainwindow.cpp" line="5051" />
      <source>Commit…</source>
      <translation>Зафиксировать…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4968" />
      <location filename="../src/mainwindow.cpp" line="5053" />
      <source>Push</source>
      <translation>Отправить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4970" />
      <location filename="../src/mainwindow.cpp" line="5055" />
      <source>Pull</source>
      <translation>Получить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4972" />
      <location filename="../src/mainwindow.cpp" line="5057" />
      <source>Create branch…</source>
      <translation>Создать ветку…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4974" />
      <location filename="../src/mainwindow.cpp" line="5059" />
      <source>Switch branch…</source>
      <translation>Переключить ветку…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4977" />
      <location filename="../src/mainwindow.cpp" line="5061" />
      <location filename="../src/mainwindow.cpp" line="7551" />
      <source>Add</source>
      <translation>Добавить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4980" />
      <location filename="../src/mainwindow.cpp" line="5063" />
      <source>Help</source>
      <translation>Справка</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4984" />
      <location filename="../src/mainwindow.cpp" line="5067" />
      <source>Check for updates</source>
      <translation>Проверить обновления</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4986" />
      <location filename="../src/mainwindow.cpp" line="5069" />
      <source>About…</source>
      <translation>О программе…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5064" />
      <source>License…</source>
      <translation>Лицензия…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5283" />
      <source>Project work time: model requests and function calls</source>
      <translation>Время работы проекта: запросы к модели и вызовы функций</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5288" />
      <source>Files changed: %1</source>
      <translation>Изменённых файлов: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5290" />
      <source>Lines added: %1</source>
      <translation>Добавлено строк: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5292" />
      <source>Lines removed: %1</source>
      <translation>Удалено строк: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5524" />
      <source>Loading chats</source>
      <translation>Загрузка чатов</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5876" />
      <source>Loading</source>
      <translation>Загрузка</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5926" />
      <source>Counting file changes</source>
      <translation>Подсчёт изменений в файлах</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6256" />
      <source>Chat %1</source>
      <translation>Чат %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6345" />
      <source>The project settings have worker presets that reference model profiles that do not exist in the program settings:

%1

Delete these presets from the project settings?</source>
      <translation>В настройках проекта есть пресеты воркеров, которые ссылаются на профили моделей, отсутствующие в настройках программы:

%1

Удалить эти пресеты из настроек проекта?</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6351" />
      <source>Missing model profiles</source>
      <translation>Удалить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6352" />
      <source>Keep</source>
      <translation>Оставить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6449" />
      <source>No recent projects</source>
      <translation>Нет недавних проектов</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6883" />
      <source>Auto</source>
      <translation>Авто</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6886" />
      <source>Model: %1
Inputs: %2</source>
      <translation>Модель: %1
Входы: %2</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6888" />
      <source>(not set)</source>
      <translation>(не задана)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6900" />
      <source>image</source>
      <translation>изображение</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6902" />
      <source>Audio</source>
      <translation>Аудио</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6904" />
      <source>Video</source>
      <translation>Видео</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6907" />
      <source>
References: %1</source>
      <translation>
Ссылки: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6916" />
      <source>No chief manager — sending will create a chat</source>
      <translation>Нет главного менеджера — отправка создаст чат</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6918" />
      <source>Message to the chief manager… Enter — send, Shift+Enter — line, drop files here</source>
      <translation>Сообщение главному менеджеру… Enter — отправить, Shift+Enter — строка, перетащите файлы сюда</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6937" />
      <source>Stopped in all chats</source>
      <translation>Остановлено во всех чатах</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7217" />
      <source>Done.</source>
      <translation>Готово.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7217" />
      <source>The Git command finished with an error.</source>
      <translation>Команда Git завершилась с ошибкой.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7354" />
      <location filename="../src/mainwindow.cpp" line="7357" />
      <location filename="../src/mainwindow.cpp" line="7387" />
      <source>Commit</source>
      <translation>Зафиксировать</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7355" />
      <source>Changes to files that Git already tracks will be recorded. New untracked files are not included in this commit.</source>
      <translation>Изменения в файлах, которые Git уже отслеживает, будут записаны. Новые неотслеживаемые файлы в этот коммит не попадут.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7372" />
      <source>Failed to write the commit message.</source>
      <translation>Не удалось записать сообщение фиксации.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7388" />
      <source>Nothing to commit.</source>
      <translation>Нечего коммитить.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7416" />
      <source>The branch has no remote copy. Push it to origin and remember the link?</source>
      <translation>У ветки нет удалённой копии. Отправить её в origin и запомнить ссылку?</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7419" />
      <source>Push to origin</source>
      <translation>Отправить в origin</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7467" />
      <location filename="../src/mainwindow.cpp" line="7471" />
      <source>Create branch</source>
      <translation>Создать ветку</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7467" />
      <source>Branch name:</source>
      <translation>Имя ветки:</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7472" />
      <source>Invalid branch name.</source>
      <translation>Недопустимое имя ветки.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7518" />
      <location filename="../src/mainwindow.cpp" line="7526" />
      <source>Switch branch</source>
      <translation>Переключить ветку</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7519" />
      <source>No other branches.</source>
      <translation>Других веток нет.</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7526" />
      <source>Branch:</source>
      <translation>Ветка:</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7526" />
      <source>Switch</source>
      <translation>Переключить</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7546" />
      <source>Add repository</source>
      <translation>Добавить репозиторий</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7547" />
      <source>There is no repository in the project directory. Create a Git repository in this folder?</source>
      <translation>В каталоге проекта нет репозитория. Создать репозиторий Git в этой папке?</translation>
    </message>
    <message>
      <source>Project tree</source>
      <translation>Дерево проекта</translation>
    </message>
    <message>
      <source>Worker</source>
      <translation>Воркер</translation>
    </message>
    <message>
      <source>Local models</source>
      <translation>Локальные модели</translation>
    </message>
    <message>
      <source>Autocomplete request</source>
      <translation>Запрос автодополнения</translation>
    </message>
    <message>
      <source>Autocomplete response</source>
      <translation>Ответ автодополнения</translation>
    </message>
    <message>
      <source>New blitz project</source>
      <translation>Новый блиц-проект</translation>
    </message>
    <message>
      <source>Blitz list</source>
      <translation>Блиц-лист</translation>
    </message>
    <message>
      <source>Blitz %1</source>
      <translation>Блиц %1</translation>
    </message>
    <message>
      <source>No blitz projects yet</source>
      <translation>Блиц-проектов пока нет</translation>
    </message>
    <message>
      <source>Delete blitz project</source>
      <translation>Удалить блиц-проект</translation>
    </message>
    <message>
      <source>Delete the blitz project "%1"?
Its folder and all files will be removed.</source>
      <translation>Удалить блиц-проект «%1»?
Папка и все файлы будут удалены.</translation>
    </message>
    <message>
      <source>Could not create a blitz project.
%1</source>
      <translation>Не удалось создать блиц-проект.
%1</translation>
    </message>
    <message>
      <source>Could not delete the blitz project folder.
%1</source>
      <translation>Не удалось удалить папку блиц-проекта.
%1</translation>
    </message>
    <message>
      <source>Blitz project deleted: %1</source>
      <translation>Блиц-проект удалён: %1</translation>
    </message>
    <message>
      <source>Rename</source>
      <translation>Переименовать</translation>
    </message>
    <message>
      <source>working</source>
      <translation>работает</translation>
    </message>
    <message>
      <source>idle</source>
      <translation>ожидает</translation>
    </message>
    <message>
      <source>root</source>
      <translation>корень</translation>
    </message>
    <message>
      <source>child</source>
      <translation>потомок</translation>
    </message>
    <message>
      <source>The continuation answer was not applied: the chat was not found.</source>
      <translation>Ответ на продолжение не применён: чат не найден.</translation>
    </message>
    <message>
      <source>The answer to the interruption was not applied: the chat was not found.</source>
      <translation>Ответ на прерывание не применён: чат не найден.</translation>
    </message>
    <message>
      <source>Close project</source>
      <translation>Закрыть проект</translation>
    </message>
    <message>
      <source>Unique</source>
      <translation>Unique</translation>
    </message>
    <message>
      <source>Notice</source>
      <translation>Уведомление</translation>
    </message>
    <message>
      <source>The agent is working: this message will reach it at the next step</source>
      <translation>Агент работает: это сообщение дойдёт до него на следующем шаге</translation>
    </message>
    <message>
      <source>Downloading model %1: %2%</source>
      <translation>Загрузка модели %1: %2%</translation>
    </message>
    <message>
      <source>Downloading models: %1</source>
      <translation>Загрузка моделей: %1</translation>
    </message>
    <message>
      <source>Model loaded: %1</source>
      <translation>Модель загружена: %1</translation>
    </message>
    <message>
      <source>Model download failed: %1</source>
      <translation>Ошибка загрузки модели %1</translation>
    </message>
    <message>
      <source>Model download failed: %1: %2</source>
      <translation>Ошибка загрузки модели %1: %2</translation>
    </message>
  </context>
  <context>
    <name>BlitzProjects</name>
    <message>
      <source>Empty %1</source>
      <translation>Пустой %1</translation>
    </message>
  </context>
  <context>
    <name>McpHub</name>
    <message>
      <location filename="../src/mcphub.cpp" line="344" />
      <source>Specify a command.</source>
      <translation>Укажите команду.</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="443" />
      <source>Specify an http or https address.</source>
      <translation>Укажите адрес http или https.</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="996" />
      <source>off</source>
      <translation>выключен</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="998" />
      <location filename="../src/mcphub.cpp" line="1008" />
      <source>connecting…</source>
      <translation>подключение…</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="1003" />
      <source>no tools</source>
      <translation>нет инструментов</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="1004" />
      <source>%1 functions</source>
      <translation>%1 функций</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="1009" />
      <source>error: %1</source>
      <translation>ошибка: %1</translation>
    </message>
    <message>
      <source>not started</source>
      <translation>не запущен</translation>
    </message>
    <message>
      <source>No such MCP server in the settings: %1</source>
      <translation>Такого MCP-сервера нет в настройках: %1</translation>
    </message>
    <message>
      <source>MCP server is disabled in the settings: %1</source>
      <translation>MCP-сервер отключён в настройках: %1</translation>
    </message>
    <message>
      <source>All %1 MCP instances are busy.</source>
      <translation>Все экземпляры MCP (%1) заняты.</translation>
    </message>
    <message>
      <source>MCP server failed to start.</source>
      <translation>MCP-сервер не запустился.</translation>
    </message>
    <message>
      <source>This MCP instance belongs to another worker.</source>
      <translation>Этот экземпляр MCP принадлежит другому воркеру.</translation>
    </message>
    <message>
      <source>No such MCP instance: %1</source>
      <translation>Такого экземпляра MCP нет: %1</translation>
    </message>
    <message>
      <source>MCP instances: %1 of %2 used</source>
      <translation>Экземпляры MCP: занято %1 из %2</translation>
    </message>
    <message>
      <source>No MCP servers are configured.</source>
      <translation>MCP-серверы не настроены.</translation>
    </message>
    <message>
      <source>Templates:</source>
      <translation>Шаблоны:</translation>
    </message>
    <message>
      <source>  %1 (%2, %3)</source>
      <translation>  %1 (%2, %3)</translation>
    </message>
    <message>
      <source>enabled</source>
      <translation>включён</translation>
    </message>
    <message>
      <source>No instance is open. Open one with mcp_control action=open.</source>
      <translation>Ни один экземпляр не открыт. Откройте его через mcp_control action=open.</translation>
    </message>
    <message>
      <source>Open instances:</source>
      <translation>Открытые экземпляры:</translation>
    </message>
    <message>
      <source>%1 tools</source>
      <translation>%1 инструментов</translation>
    </message>
    <message>
      <source>starting…</source>
      <translation>запуск…</translation>
    </message>
    <message>
      <source>  %1: %2, owner %3, %4</source>
      <translation>  %1: %2, владелец %3, %4</translation>
    </message>
    <message>
      <source>The MCP server "%1" is not open. Call mcp_control with action=open and server=%1 first.</source>
      <translation>MCP-сервер "%1" не открыт. Сначала вызовите mcp_control с action=open и server=%1.</translation>
    </message>
  </context>
  <context>
    <name>OpenAiCompatibleClient</name>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="430" />
      <source>The client is busy with a previous request.</source>
      <translation>Клиент занят предыдущим запросом.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="440" />
      <source>Qt was built without SSL. Put the OpenSSL libraries next to the program.</source>
      <translation>Qt собрана без SSL. Положите библиотеки OpenSSL рядом с программой.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="545" />
      <source>No API key set in the profile "%1".</source>
      <translation>В профиле "%1" не задан ключ API.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="555" />
      <source>HTTP 401: invalid API key.</source>
      <translation>HTTP 401: неверный API-ключ.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="557" />
      <source>HTTP 413: request too large.</source>
      <translation>HTTP 413: слишком большой запрос.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="559" />
      <source>HTTP 429: too many requests, wait and retry.</source>
      <translation>HTTP 429: слишком частые запросы, подождите и повторите.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="565" />
      <source>HTTP %1: the server is temporarily unavailable. %2</source>
      <translation>HTTP %1: сервер временно недоступен. %2</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="566" />
      <source>HTTP %1: the server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1: сервер временно недоступен, повторите позже.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="569" />
      <source>HTTP %1: %2</source>
      <translation>HTTP %1: %2</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="570" />
      <source>HTTP %1</source>
      <translation>HTTP %1</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="658" />
      <source>Request canceled.</source>
      <translation>Запрос отменён.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="660" />
      <source>The model did not respond within %1 s — request aborted by timeout. Retry the request or increase the timeout in the settings.</source>
      <translation>Модель не ответила за %1 с — запрос прерван по таймауту. Повторите запрос или увеличьте таймаут в настройках.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="664" />
      <source>network error: %1</source>
      <translation>сетевая ошибка: %1</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="861" />
      <source>Network error: empty response.</source>
      <translation>Сетевая ошибка: пустой ответ.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="1116" />
      <source>Invalid JSON: %1</source>
      <translation>Некорректный JSON: %1</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="1122" />
      <source>The API response is not a JSON object.</source>
      <translation>Ответ API не является JSON-объектом.</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="1142" />
      <source>The response has no choices.</source>
      <translation>В ответе нет choices.</translation>
    </message>
    <message>
      <source>Network error: %1</source>
      <translation>Ошибка сети: %1</translation>
    </message>
    <message>
      <source>The local model server is not available.</source>
      <translation>Локальный сервер модели недоступен.</translation>
    </message>
  </context>
  <context>
    <name>ProjectTreeDock</name>
    <message>
      <location filename="../src/projecttreedock.cpp" line="630" />
      <location filename="../src/projecttreedock.cpp" line="637" />
      <location filename="../src/projecttreedock.cpp" line="766" />
      <location filename="../src/projecttreedock.cpp" line="775" />
      <source>Project</source>
      <translation>Проект</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="649" />
      <location filename="../src/projecttreedock.cpp" line="777" />
      <source>No project open</source>
      <translation>Проект не открыт</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="755" />
      <location filename="../src/projecttreedock.cpp" line="780" />
      <source>Project — %1</source>
      <translation>Проект — %1</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1209" />
      <location filename="../src/projecttreedock.cpp" line="1349" />
      <location filename="../src/projecttreedock.cpp" line="1364" />
      <source>Copying</source>
      <translation>Копирование</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1210" />
      <source>«%1» already exists. Replace it?</source>
      <translation>«%1» уже существует. Заменить?</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1211" />
      <source>Replace</source>
      <translation>Заменить</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1212" />
      <source>Replace all</source>
      <translation>Заменить все</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1213" />
      <source>Skip</source>
      <translation>Пропустить</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1214" />
      <location filename="../src/projecttreedock.cpp" line="1474" />
      <source>Cancel</source>
      <translation>Отмена</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1244" />
      <location filename="../src/projecttreedock.cpp" line="1269" />
      <location filename="../src/projecttreedock.cpp" line="1276" />
      <location filename="../src/projecttreedock.cpp" line="1300" />
      <location filename="../src/projecttreedock.cpp" line="1307" />
      <location filename="../src/projecttreedock.cpp" line="1314" />
      <source>Could not copy: %1</source>
      <translation>Не удалось скопировать: %1</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1254" />
      <source>Cannot copy a directory into itself.</source>
      <translation>Нельзя скопировать каталог внутрь самого себя.</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1350" />
      <source>Cannot copy here.</source>
      <translation>Копировать сюда нельзя.</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1381" />
      <source>Open</source>
      <translation>Открыть</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1386" />
      <source>Show in Explorer</source>
      <translation>Показать в проводнике</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1389" />
      <source>Copy path</source>
      <translation>Копировать путь</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1397" />
      <location filename="../src/projecttreedock.cpp" line="1473" />
      <source>Delete</source>
      <translation>Удалить</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1452" />
      <location filename="../src/projecttreedock.cpp" line="1471" />
      <location filename="../src/projecttreedock.cpp" line="1490" />
      <source>Deleting</source>
      <translation>Удаление</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1453" />
      <source>Cannot delete the project root.</source>
      <translation>Нельзя удалить корень проекта.</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1462" />
      <source>Delete the directory «%1» and all of its contents?</source>
      <translation>Удалить каталог «%1» и всё его содержимое?</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1464" />
      <source>Delete «%1»?</source>
      <translation>Удалить «%1»?</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1467" />
      <source>Delete the selection (%1)?</source>
      <translation>Удалить выбранное (%1)?</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1491" />
      <source>Could not delete: %1</source>
      <translation>Не удалось удалить: %1</translation>
    </message>
  </context>
  <context>
    <name>QObject</name>
    <message>
      <source>supports thinking level</source>
      <translation>поддерживает уровень мышления</translation>
    </message>
    <message>
      <source>supports thinking level=%1</source>
      <translation>поддерживает уровень мышления=%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2396" />
      <source>delegate</source>
      <translation>поручить</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2398" />
      <location filename="../src/settingstools.cpp" line="846" />
      <source>Tool</source>
      <translation>Инструмент</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2399" />
      <source>self</source>
      <translation>сам</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2418" />
      <source>Action plan</source>
      <translation>План действий</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2427" />
      <source>Steps</source>
      <translation>Шаги</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2446" />
      <source>Why: %1</source>
      <translation>Зачем: %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2977" />
      <source>%1 h %2 min %3 s</source>
      <translation>%1 ч %2 мин %3 с</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2979" />
      <source>%1 min %2 s</source>
      <translation>%1 мин %2 с</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2980" />
      <source>%1 s</source>
      <translation>%1 с</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="249" />
      <source>Insert your resource and deployment name.</source>
      <translation>Подставьте свой resource и имя deployment.</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="256" />
      <source>Insert ACCOUNT_ID.</source>
      <translation>Подставьте ACCOUNT_ID.</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="360" />
      <source>Check the provider's /audio/generations endpoint.</source>
      <translation>Проверьте конечную точку /audio/generations у провайдера.</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="366" />
      <source>Depends on the provider's support on OpenRouter.</source>
      <translation>Зависит от поддержки провайдера в OpenRouter.</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="374" />
      <source>Often an async job; the response may be an id/status.</source>
      <translation>Часто async job; ответ может быть id/status.</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="380" />
      <source>Check the model id in the OpenRouter catalog.</source>
      <translation>Уточните model id в каталоге OpenRouter.</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="304" />
      <location filename="../src/projectfiletools.cpp" line="1232" />
      <source>Create file outside the project:
%1</source>
      <translation>Создать файл вне проекта:
%1</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="457" />
      <location filename="../src/projectfiletools.cpp" line="637" />
      <source>Modify file outside the project:
%1</source>
      <translation>Изменить файл вне проекта:
%1</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="1109" />
      <source>Delete file outside the project:
%1</source>
      <translation>Удалить файл вне проекта:
%1</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="1228" />
      <source>Rename or move outside the project:
%1
→ %2</source>
      <translation>Переименовать или переместить вне проекта:
%1
→ %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="70" />
      <source>Project settings</source>
      <translation>Настройки проекта</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="71" />
      <source>program settings</source>
      <translation>настройки программы</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="306" />
      <source>limits and action control</source>
      <translation>лимиты и контроль действий</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="308" />
      <source>model profiles (without API keys)</source>
      <translation>профили моделей (без ключей API)</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="310" />
      <source>worker presets</source>
      <translation>пресеты воркеров</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="312" />
      <source>MCP servers</source>
      <translation>Серверы MCP</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="314" />
      <source>all sections (API keys are not revealed)</source>
      <translation>все разделы (ключи API не раскрываются)</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="316" />
      <source>Read %1: %2</source>
      <translation>Прочитать %1: %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="319" />
      <location filename="../src/settingstools.cpp" line="1544" />
      <source>
Why: %1</source>
      <translation>
Почему: %1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="462" />
      <source>name=%1</source>
      <translation>имя=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="464" />
      <source>API address=%1</source>
      <translation>адрес API=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="466" />
      <source>model=%1</source>
      <translation>модель=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="468" />
      <source>task class=%1</source>
      <translation>класс задач=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="470" />
      <source>purpose=%1</source>
      <translation>назначение=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="472" />
      <source>balance URL=%1</source>
      <translation>URL баланса=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="474" />
      <source>balance JSON path=%1</source>
      <translation>JSON путь баланса=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="476" />
      <source>request path=%1</source>
      <translation>путь запроса=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="478" />
      <source>task status path=%1</source>
      <translation>путь статуса задачи=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="480" />
      <source>model catalog=%1</source>
      <translation>каталог моделей=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="482" />
      <source>extra request fields=%1</source>
      <translation>доп. поля запроса=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="484" />
      <source>function call limit=%1</source>
      <translation>лимит вызовов функций=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="486" />
      <source>context cap=%1</source>
      <translation>потолок контекста=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="496" />
      <source>name</source>
      <translation>имя</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="498" />
      <source>API address</source>
      <translation>адрес API</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="500" />
      <source>model</source>
      <translation>модель</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="502" />
      <source>task class</source>
      <translation>класс задач</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="504" />
      <source>purpose</source>
      <translation>назначение</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="506" />
      <source>balance URL</source>
      <translation>URL баланса</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="508" />
      <source>balance JSON path</source>
      <translation>JSON путь баланса</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="510" />
      <source>Request path</source>
      <translation>Путь запроса</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="512" />
      <source>Task status path</source>
      <translation>Путь статуса задачи</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="514" />
      <source>Model catalog</source>
      <translation>Каталог моделей</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="516" />
      <source>extra request fields</source>
      <translation>доп. поля запроса</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="518" />
      <source>function call limit</source>
      <translation>лимит вызовов функций</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="562" />
      <source>(empty)</source>
      <translation>(пусто)</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="579" />
      <location filename="../src/settingstools.cpp" line="962" />
      <location filename="../src/settingstools.cpp" line="1001" />
      <source>%1: %2 → %3</source>
      <translation>%1: %2 → %3</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="749" />
      <source>Add model profile: %1 (API key stays empty)</source>
      <translation>Добавить профиль модели: %1 (ключ API останется пустым)</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="779" />
      <source>Change model profile "%1": %2</source>
      <translation>Изменить профиль модели "%1": %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="798" />
      <source>Delete model profile "%1" (%2) and presets on it</source>
      <translation>Удалить профиль модели «%1» (%2) и пресеты на нём</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="847" />
      <source>Executor</source>
      <translation>Исполнитель</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="874" />
      <source>Add worker preset: %1</source>
      <translation>Добавить пресет воркера: %1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="900" />
      <source>Change worker preset %1 → %2</source>
      <translation>Изменить пресет воркера %1 → %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="920" />
      <source>Delete worker preset %1</source>
      <translation>Удалить пресет воркера %1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1003" />
      <location filename="../src/settingstools.cpp" line="1004" />
      <source>yes</source>
      <translation>Да</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1003" />
      <location filename="../src/settingstools.cpp" line="1004" />
      <source>no</source>
      <translation>Нет</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1025" />
      <source>Root preset: %1</source>
      <translation>Корневой пресет: %1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1048" />
      <source>Allow without confirmation commands: %1</source>
      <translation>Разрешить без подтверждения команды: %1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1066" />
      <source>Require confirmation again for commands: %1</source>
      <translation>Снова требовать подтверждение для команд: %1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1088" />
      <source>environment set</source>
      <translation>среда задана</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1090" />
      <source>headers set</source>
      <translation>заголовки заданы</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1092" />
      <source>disabled</source>
      <translation>выключен</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1205" />
      <source>Add MCP server "%1": %2</source>
      <translation>Добавить MCP-сервер "%1": %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1233" />
      <source>Change MCP server "%1": %2</source>
      <translation>Изменить MCP-сервер "%1": %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1252" />
      <source>Delete MCP server "%1"</source>
      <translation>Удалить MCP-сервер "%1"</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1539" />
      <source>Change %1:</source>
      <translation>Изменить %1:</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="129" />
      <source>Git not found. Install Git and restart the program.</source>
      <translation>Git не найден. Установите Git и перезапустите программу.</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="146" />
      <source>Failed to start Git.</source>
      <translation>Не удалось запустить Git.</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="153" />
      <source>Running Git…</source>
      <translation>Выполняю Git…</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="154" />
      <source>Cancel</source>
      <translation>Отмена</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="155" />
      <source>Version control</source>
      <translation>Контроль версий</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="202" />
      <source>Canceled.</source>
      <translation>Отменено.</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="209" />
      <source>The Git command did not finish in time.</source>
      <translation>Команда Git не завершилась вовремя.</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="235" />
      <source>The Git command finished with an error.</source>
      <translation>Команда Git завершилась с ошибкой.</translation>
    </message>
    <message>
      <source>context cap</source>
      <translation>предел контекста</translation>
    </message>
    <message>
      <source>executor</source>
      <translation>исполнитель</translation>
    </message>
    <message>
      <source>model catalog</source>
      <translation>каталог моделей</translation>
    </message>
    <message>
      <source>project settings</source>
      <translation>настройки проекта</translation>
    </message>
    <message>
      <source>request path</source>
      <translation>путь запроса</translation>
    </message>
    <message>
      <source>task status path</source>
      <translation>путь статуса задачи</translation>
    </message>
    <message>
      <source>tool</source>
      <translation>инструмент</translation>
    </message>
    <message>
      <source>local model=%1</source>
      <translation>локальная модель=%1</translation>
    </message>
  </context>
  <context>
    <name>QwenCloudClient</name>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="53" />
      <source>No Qwen Cloud API key set. Create a key: https://www.qwencloud.com/</source>
      <translation>Не задан API-ключ Qwen Cloud. Создайте ключ: https://www.qwencloud.com/</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="62" />
      <source>HTTP 401: Qwen Cloud key rejected. Check the key at https://www.qwencloud.com/</source>
      <translation>HTTP 401: ключ Qwen Cloud отклонён. Проверьте ключ на https://www.qwencloud.com/</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="66" />
      <source>HTTP 402: no funds on the Qwen Cloud account or the quota is exhausted.</source>
      <translation>HTTP 402: на счёте Qwen Cloud нет средств или исчерпана квота.</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="70" />
      <source>HTTP 429: Qwen Cloud limit reached, wait and retry.</source>
      <translation>HTTP 429: лимит Qwen Cloud исчерпан, подождите и повторите.</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="74" />
      <source>HTTP %1: the Qwen Cloud server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1: сервер Qwen Cloud временно недоступен, повторите позже.</translation>
    </message>
  </context>
  <context>
    <name>SettingsPage</name>
    <message>
      <source>Supports thinking level</source>
      <translation>Поддерживает уровень мышления</translation>
    </message>
    <message>
      <source>The profile's API accepts a thinking depth (reasoning_effort / enable_thinking / thinking). Known providers are detected automatically; tick this for a custom gateway.</source>
      <translation>API профиля принимает глубину мышления (reasoning_effort / enable_thinking / thinking). Известные провайдеры определяются автоматически; отметьте это для своего шлюза.</translation>
    </message>
    <message>
      <source>Request autocomplete</source>
      <translation>Автодополнение запроса</translation>
    </message>
    <message>
      <source>Model profile</source>
      <translation>Профиль модели</translation>
    </message>
    <message>
      <source>Hint length</source>
      <translation>Длина подсказки</translation>
    </message>
    <message>
      <source> tokens</source>
      <translation> токенов</translation>
    </message>
    <message>
      <source>Delay after typing</source>
      <translation>Задержка после ввода</translation>
    </message>
    <message>
      <source>Conversation context size</source>
      <translation>Размер предварительного контекста, символов</translation>
    </message>
    <message>
      <source> chars</source>
      <translation> симв.</translation>
    </message>
    <message>
      <source>How many last characters of the main worker conversation are sent to the model before the instruction, so the hint follows the talk. The fragment is cut at a message or word boundary. 0 — do not send any.</source>
      <translation>Сколько последних символов разговора главного воркера отправлять модели перед инструкцией, чтобы подсказка продолжала текущий разговор. Вырезка обрезается по границе реплики или слова. 0 — не отправлять.</translation>
    </message>
    <message>
      <source> ms</source>
      <translation> мс</translation>
    </message>
    <message>
      <source>Disabled</source>
      <translation>Выключено</translation>
    </message>
    <message>
      <source>Local models</source>
      <translation>Локальные модели</translation>
    </message>
    <message>
      <source>The model catalog config/models.ini is missing or empty.</source>
      <translation>Каталог моделей config/models.ini отсутствует или пуст.</translation>
    </message>
    <message>
      <source>Download</source>
      <translation>Скачать</translation>
    </message>
    <message>
      <source>Delete</source>
      <translation>Удалить</translation>
    </message>
    <message>
      <source>License</source>
      <translation>Лицензия</translation>
    </message>
    <message>
      <source>Downloading %1 %</source>
      <translation>скачивается %1 %</translation>
    </message>
    <message>
      <source>Downloaded</source>
      <translation>скачана</translation>
    </message>
    <message>
      <source>Not downloaded</source>
      <translation>не скачана</translation>
    </message>
    <message>
      <source>Profile %1</source>
      <translation>профиль %1</translation>
    </message>
    <message>
      <source>Local model on this computer</source>
      <translation>локальная модель на этом компьютере</translation>
    </message>
    <message>
      <source>Delete model</source>
      <translation>Удалить модель</translation>
    </message>
    <message>
      <source>Remove the downloaded weights of %1? The profile local-%2 stays.</source>
      <translation>Удалить скачанные веса модели %1? Профиль local-%2 останется.</translation>
    </message>
    <message>
      <source>The download of %1 failed: %2</source>
      <translation>Скачивание %1 не удалось: %2</translation>
    </message>
    <message>
      <source>%1 - %2 (port %3)</source>
      <translation>%1 - %2 (порт %3)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="231" />
      <location filename="../src/settingspage.cpp" line="418" />
      <source>Display</source>
      <translation>Отображение</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="233" />
      <location filename="../src/settingspage.cpp" line="435" />
      <source>Show forwarded context between workers</source>
      <translation>Показывать пересылаемый контекст между воркерами</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="235" />
      <location filename="../src/settingspage.cpp" line="437" />
      <source>Child worker reports and other forwarded context in worker chats and in the log. Does not affect model history.</source>
      <translation>Отчёты дочерних воркеров и другой пересланный контекст в чатах воркеров и в журнале. На историю модели не влияет.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="237" />
      <location filename="../src/settingspage.cpp" line="442" />
      <source>View requests and responses</source>
      <translation>Просмотр запросов и ответов</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="238" />
      <location filename="../src/settingspage.cpp" line="444" />
      <source>Every text request and every model response is shown in a modal window. While the window is open, no data is sent to the model.</source>
      <translation>Каждый текстовый запрос и каждый ответ модели показываются в модальном окне. Пока окно открыто, данные модели не отправляются.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="248" />
      <location filename="../src/settingspage.cpp" line="420" />
      <source>Context</source>
      <translation>Контекст</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="250" />
      <location filename="../src/settingspage.cpp" line="423" />
      <source>Drop large files from context</source>
      <translation>Удалять большие файлы из контекста</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="252" />
      <location filename="../src/settingspage.cpp" line="425" />
      <source>The file body is dropped only when the model asks for FILE_DROP and it is not below the threshold. Small files stay.</source>
      <translation>Тело файла отбрасывается только когда модель просит FILE_DROP и файл не меньше порога. Маленькие файлы остаются.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="256" />
      <location filename="../src/settingspage.cpp" line="429" />
      <source> KB</source>
      <translation> КБ</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="258" />
      <source>File body size in context. Smaller fragments are not dropped.</source>
      <translation>Размер тела файла в контексте. Меньшие фрагменты не удаляются.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="261" />
      <location filename="../src/settingspage.cpp" line="431" />
      <source>Size threshold:</source>
      <translation>Порог размера:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="356" />
      <location filename="../src/settingspage.cpp" line="398" />
      <source>Language</source>
      <translation>Язык</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="373" />
      <location filename="../src/settingspage.cpp" line="400" />
      <source>Interface language</source>
      <translation>Язык интерфейса</translation>
    </message>
    <message>
      <source>Model language</source>
      <translation>Язык модели</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="450" />
      <location filename="../src/settingspage.cpp" line="881" />
      <source>Model profiles</source>
      <translation>Профили моделей</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="452" />
      <location filename="../src/settingspage.cpp" line="1969" />
      <source>profile name</source>
      <translation>имя профиля</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="454" />
      <location filename="../src/settingspage.cpp" line="1973" />
      <source>model id</source>
      <translation>идентификатор модели</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="456" />
      <location filename="../src/settingspage.cpp" line="1976" />
      <source>API token</source>
      <translation>токен API</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="459" />
      <location filename="../src/settingspage.cpp" line="1993" />
      <source>empty = auto; DeepSeek /user/balance, Qwen /api/v1/quotas</source>
      <translation>пусто = авто; DeepSeek /user/balance, Qwen /api/v1/quotas</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="462" />
      <location filename="../src/settingspage.cpp" line="1996" />
      <source>opt. JSON path: data.credits or balance_infos.0.total_balance</source>
      <translation>опц. путь JSON: data.credits или balance_infos.0.total_balance</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="464" />
      <location filename="../src/settingspage.cpp" line="527" />
      <location filename="../src/settingspage.cpp" line="714" />
      <location filename="../src/settingspage.cpp" line="896" />
      <location filename="../src/settingspage.cpp" line="956" />
      <location filename="../src/settingspage.cpp" line="2849" />
      <source>Add</source>
      <translation>Добавить</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="466" />
      <location filename="../src/settingspage.cpp" line="529" />
      <location filename="../src/settingspage.cpp" line="897" />
      <location filename="../src/settingspage.cpp" line="957" />
      <source>Copy</source>
      <translation>Копировать</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="468" />
      <location filename="../src/settingspage.cpp" line="531" />
      <location filename="../src/settingspage.cpp" line="716" />
      <location filename="../src/settingspage.cpp" line="898" />
      <location filename="../src/settingspage.cpp" line="958" />
      <location filename="../src/settingspage.cpp" line="2850" />
      <source>Edit</source>
      <translation>Редактировать</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="470" />
      <location filename="../src/settingspage.cpp" line="533" />
      <location filename="../src/settingspage.cpp" line="718" />
      <location filename="../src/settingspage.cpp" line="899" />
      <location filename="../src/settingspage.cpp" line="959" />
      <location filename="../src/settingspage.cpp" line="2851" />
      <location filename="../src/settingspage.cpp" line="3061" />
      <source>Delete</source>
      <translation>Удалить</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="473" />
      <location filename="../src/settingspage.cpp" line="2157" />
      <source>Profile name:</source>
      <translation>Имя профиля:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="474" />
      <location filename="../src/settingspage.cpp" line="2158" />
      <source>API address:</source>
      <translation>Адрес API:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="475" />
      <location filename="../src/settingspage.cpp" line="2159" />
      <source>Model:</source>
      <translation>Модель:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="476" />
      <location filename="../src/settingspage.cpp" line="2160" />
      <source>Token:</source>
      <translation>Токен:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="477" />
      <location filename="../src/settingspage.cpp" line="2161" />
      <source>API task class:</source>
      <translation>Класс задачи API:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="478" />
      <location filename="../src/settingspage.cpp" line="2162" />
      <source>Model purpose:</source>
      <translation>Назначение модели:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="479" />
      <location filename="../src/settingspage.cpp" line="2163" />
      <source>Balance URL:</source>
      <translation>URL баланса:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="480" />
      <location filename="../src/settingspage.cpp" line="2164" />
      <source>Balance JSON path:</source>
      <translation>JSON-путь баланса:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="484" />
      <location filename="../src/settingspage.cpp" line="1990" />
      <source>briefly: what task this model is for, e.g. image generation / segmentation</source>
      <translation>кратко: для какой задачи эта модель, напр. генерация картинок / сегментация</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="495" />
      <location filename="../src/settingspage.cpp" line="1634" />
      <location filename="../src/settingspage.cpp" line="1980" />
      <source>Image generation</source>
      <translation>Генерация изображений</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="498" />
      <location filename="../src/settingspage.cpp" line="1636" />
      <location filename="../src/settingspage.cpp" line="1981" />
      <source>Speech (TTS/STT)</source>
      <translation>Речь (TTS/STT)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="501" />
      <location filename="../src/settingspage.cpp" line="1638" />
      <location filename="../src/settingspage.cpp" line="1982" />
      <source>Audio generation</source>
      <translation>Генерация аудио</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="504" />
      <location filename="../src/settingspage.cpp" line="1640" />
      <location filename="../src/settingspage.cpp" line="1983" />
      <source>Video generation</source>
      <translation>Генерация видео</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="507" />
      <location filename="../src/settingspage.cpp" line="1387" />
      <location filename="../src/settingspage.cpp" line="1642" />
      <location filename="../src/settingspage.cpp" line="1984" />
      <source>Embeddings</source>
      <translation>Эмбеддинги</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="510" />
      <location filename="../src/settingspage.cpp" line="1092" />
      <location filename="../src/settingspage.cpp" line="1388" />
      <location filename="../src/settingspage.cpp" line="1644" />
      <location filename="../src/settingspage.cpp" line="1985" />
      <source>Decisions</source>
      <translation>Decisions (решения)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="513" />
      <location filename="../src/settingspage.cpp" line="1095" />
      <location filename="../src/settingspage.cpp" line="1389" />
      <location filename="../src/settingspage.cpp" line="1646" />
      <location filename="../src/settingspage.cpp" line="1986" />
      <source>Other</source>
      <translation>Другое</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="517" />
      <location filename="../src/settingspage.cpp" line="1649" />
      <location filename="../src/settingspage.cpp" line="1979" />
      <source>LLM (text / agent)</source>
      <translation>LLM (текст / агент)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="525" />
      <location filename="../src/settingspage.cpp" line="939" />
      <location filename="../src/settingspage.cpp" line="1224" />
      <location filename="../src/settingspage.cpp" line="2495" />
      <location filename="../src/settingspage.cpp" line="2508" />
      <source>Workers</source>
      <translation>Воркеры</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="536" />
      <location filename="../src/settingspage.cpp" line="2448" />
      <source>Worker type:</source>
      <translation>Тип воркера:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="537" />
      <location filename="../src/settingspage.cpp" line="2449" />
      <source>Model profile:</source>
      <translation>Профиль модели:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="549" />
      <location filename="../src/settingspage.cpp" line="1060" />
      <location filename="../src/settingspage.cpp" line="1618" />
      <location filename="../src/settingspage.cpp" line="2244" />
      <source>Tool</source>
      <translation>Инструмент</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="555" />
      <location filename="../src/settingspage.cpp" line="1066" />
      <location filename="../src/settingspage.cpp" line="1623" />
      <location filename="../src/settingspage.cpp" line="2243" />
      <source>Executor</source>
      <translation>Исполнитель</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="564" />
      <location filename="../src/settingspage.cpp" line="996" />
      <source>Root executor preset when creating a project and clearing a session. Only an executor preset can be selected.</source>
      <translation>Пресет корневого исполнителя при создании проекта и очистке сессии. Выбрать можно только пресет исполнителя.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="568" />
      <location filename="../src/settingspage.cpp" line="1001" />
      <source>Root executor preset:</source>
      <translation>Пресет корневого исполнителя:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="571" />
      <location filename="../src/settingspage.cpp" line="1012" />
      <source>The main chat is level 0. At maximum depth the executor no longer creates children.</source>
      <translation>Главный чат — уровень 0. На максимальной глубине исполнитель больше не создаёт дочерних.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="574" />
      <location filename="../src/settingspage.cpp" line="1018" />
      <source>How many workers call the model at the same time. The rest wait in a queue and start when a slot frees up.</source>
      <translation>Сколько воркеров одновременно обращаются к модели. Остальные ждут в очереди и стартуют, когда освобождается место.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="579" />
      <location filename="../src/settingspage.cpp" line="1027" />
      <source> s</source>
      <translation> с</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="580" />
      <location filename="../src/settingspage.cpp" line="1028" />
      <source>How long to wait for a model answer to one request. If the server stays silent longer, the request is aborted with a timeout error instead of hanging forever.</source>
      <translation>Сколько ждать ответа модели на один запрос. Если сервер молчит дольше, запрос прерывается по таймауту, а не висит бесконечно.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="586" />
      <location filename="../src/settingspage.cpp" line="1036" />
      <source>Maximum nesting depth:</source>
      <translation>Максимальная глубина вложенности:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="588" />
      <location filename="../src/settingspage.cpp" line="1037" />
      <source>Workers running at once:</source>
      <translation>Одновременно работающих воркеров:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="589" />
      <location filename="../src/settingspage.cpp" line="1038" />
      <source>Model response timeout:</source>
      <translation>Таймаут ответа модели:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="595" />
      <location filename="../src/settingspage.cpp" line="2169" />
      <source>Function call limit:</source>
      <translation>Лимит вызовов функций:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="596" />
      <location filename="../src/settingspage.cpp" line="2175" />
      <source>Context cap:</source>
      <translation>Потолок контекста:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="600" />
      <source>Maximum function calls per turn (up to 10000). After the limit the worker must finish the task.</source>
      <translation>Максимальное число вызовов функций за ход (до 10000). После лимита исполнитель обязан завершить задачу.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="604" />
      <location filename="../src/settingspage.cpp" line="606" />
      <location filename="../src/settingspage.cpp" line="1679" />
      <location filename="../src/settingspage.cpp" line="2028" />
      <location filename="../src/settingspage.cpp" line="2034" />
      <location filename="../src/settingspage.cpp" line="2046" />
      <source>model window</source>
      <translation>окно модели</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="609" />
      <location filename="../src/settingspage.cpp" line="2537" />
      <source>Project</source>
      <translation>Проект</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="612" />
      <location filename="../src/settingspage.cpp" line="2554" />
      <source>Action control</source>
      <translation>Контроль действий</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="615" />
      <location filename="../src/settingspage.cpp" line="2557" />
      <source>Command line control</source>
      <translation>Контроль командной строки</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="617" />
      <location filename="../src/settingspage.cpp" line="2559" />
      <source>Ask for confirmation before running commands. The "always" list applies to this settings scope.</source>
      <translation>Спрашивать подтверждение перед запуском команд. Список "всегда" действует в пределах этой области настроек.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="623" />
      <location filename="../src/settingspage.cpp" line="2562" />
      <source>Control of files outside the working directory</source>
      <translation>Контроль изменения файлов вне рабочей директории</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="625" />
      <location filename="../src/settingspage.cpp" line="2564" />
      <source>Ask for confirmation when creating, changing, or deleting files outside the project.</source>
      <translation>Запрашивать подтверждение при создании, изменении или удалении файлов вне проекта.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="630" />
      <location filename="../src/settingspage.cpp" line="2566" />
      <source>Control of system settings changes</source>
      <translation>Контроль изменения настроек системы</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="632" />
      <location filename="../src/settingspage.cpp" line="2568" />
      <source>Ask for confirmation for commands touching system settings (reg, netsh, sc, etc.), even if command line control is off.</source>
      <translation>Спрашивать подтверждение для команд, затрагивающих системные настройки (reg, netsh, sc и т. п.), даже если контроль командной строки выключен.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="636" />
      <location filename="../src/settingspage.cpp" line="2580" />
      <source>Granted "always" permissions:</source>
      <translation>Выданные разрешения "всегда":</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="638" />
      <location filename="../src/settingspage.cpp" line="2577" />
      <source>Revoke permission</source>
      <translation>Отозвать разрешение</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="641" />
      <location filename="../src/settingspage.cpp" line="2679" />
      <source>Appearance</source>
      <translation>Оформление</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="643" />
      <location filename="../src/settingspage.cpp" line="2699" />
      <source>Apply appearance</source>
      <translation>Применить оформление</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="646" />
      <location filename="../src/settingspage.cpp" line="2731" />
      <source>Font size:</source>
      <translation>Размер шрифта:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="647" />
      <source>Text color:</source>
      <translation>Цвет текста:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="648" />
      <source>Background color:</source>
      <translation>Цвет фона:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="649" />
      <source>Panel color:</source>
      <translation>Цвет панели:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="650" />
      <source>Accent color:</source>
      <translation>Цвет акцента:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="652" />
      <source>Chat: user messages:</source>
      <translation>Чат: сообщения пользователя:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="654" />
      <source>Chat: assistant messages:</source>
      <translation>Чат: сообщения ассистента:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="656" />
      <source>Chat: other messages:</source>
      <translation>Чат: прочие сообщения:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="712" />
      <location filename="../src/settingspage.cpp" line="2843" />
      <source>MCP servers</source>
      <translation>Серверы MCP</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="720" />
      <location filename="../src/settingspage.cpp" line="2852" />
      <source>Refresh</source>
      <translation>Обновить</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="724" />
      <location filename="../src/settingspage.cpp" line="2845" />
      <source>Connects external tools via the MCP protocol: a local program (stdio) or an HTTP address.</source>
      <translation>Подключает внешние инструменты по протоколу MCP: локальная программа (stdio) или HTTP-адрес.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="779" />
      <source>No project is open. Open or create one via the "File" menu.</source>
      <translation>Проект не открыт. Откройте или создайте его через меню "Файл".</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="846" />
      <source>Model keys</source>
      <translation>Ключи моделей</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="847" />
      <source>This computer could not decrypt keys: %1. They were saved on another machine or by another build of the program. Enter the keys again in the model profiles.</source>
      <translation>Этот компьютер не смог расшифровать ключи: %1. Они сохранены на другой машине или другой сборкой программы. Введите ключи заново в профилях моделей.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="894" />
      <location filename="../src/settingspage.cpp" line="954" />
      <source>Read-only. To edit, double-click or use "Edit".</source>
      <translation>Только для чтения. Чтобы править, дважды щёлкните или нажмите "Правка".</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="902" />
      <source>A new profile with the address, model, token, and other parameters of the selected one.</source>
      <translation>Новый профиль с адресом, моделью, токеном и остальными параметрами выбранного.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="962" />
      <source>A new worker with the type and model profile of the selected one.</source>
      <translation>Новый воркер с типом и профилем модели выбранного.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1077" />
      <source>image</source>
      <translation>изображение</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1080" />
      <location filename="../src/settingspage.cpp" line="1384" />
      <source>Speech</source>
      <translation>Речь</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1083" />
      <location filename="../src/settingspage.cpp" line="1385" />
      <source>Audio</source>
      <translation>Аудио</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1086" />
      <location filename="../src/settingspage.cpp" line="1386" />
      <source>Video</source>
      <translation>Видео</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1089" />
      <source>Embedding</source>
      <translation>Эмбеддинги</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1099" />
      <location filename="../src/settingspage.cpp" line="1382" />
      <source>LLM</source>
      <translation>LLM</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1106" />
      <location filename="../src/settingspage.cpp" line="1726" />
      <source>no profile selected</source>
      <translation>профиль не выбран</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1225" />
      <source>First add at least one model profile in the program settings.</source>
      <translation>Сначала добавьте хотя бы один профиль модели в настройках программы.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1227" />
      <location filename="../src/settingspage.cpp" line="1465" />
      <location filename="../src/settingspage.cpp" line="2180" />
      <location filename="../src/settingspage.cpp" line="2196" />
      <location filename="../src/settingspage.cpp" line="2457" />
      <location filename="../src/settingspage.cpp" line="2497" />
      <location filename="../src/settingspage.cpp" line="2510" />
      <location filename="../src/settingspage.cpp" line="2970" />
      <source>OK</source>
      <translation>ОК</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1285" />
      <source>Delete worker "%1"?</source>
      <translation>Удалить воркера "%1"?</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1287" />
      <source>Delete selected workers (%1)?

%2</source>
      <translation>Удалить выбранных исполнителей (%1)?

%2</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1290" />
      <source>Delete workers</source>
      <translation>Удаление воркеров</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1293" />
      <location filename="../src/settingspage.cpp" line="1558" />
      <source>Yes</source>
      <translation>Да</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1294" />
      <location filename="../src/settingspage.cpp" line="1559" />
      <source>No</source>
      <translation>Нет</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1325" />
      <location filename="../src/settingspage.cpp" line="1329" />
      <location filename="../src/settingspage.cpp" line="1486" />
      <location filename="../src/settingspage.cpp" line="1965" />
      <source>New profile</source>
      <translation>Новый профиль</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1352" />
      <location filename="../src/settingspage.cpp" line="2149" />
      <source>Profile</source>
      <translation>Профиль</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1354" />
      <location filename="../src/settingspage.cpp" line="2151" />
      <source> (copy)</source>
      <translation> (копия)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1377" />
      <source>Model presets</source>
      <translation>Пресеты моделей</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1381" />
      <source>All classes</source>
      <translation>Все классы</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1383" />
      <source>Images</source>
      <translation>Эмбеддинги</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1405" />
      <source>Empty profile (manual)</source>
      <translation>Пустой профиль (вручную)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1444" />
      <source>Provider: %1
Class: %2
URL: %3
Model: %4</source>
      <translation>Провайдер: %1
Класс: %2
URL: %3
Модель: %4</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1450" />
      <source>
Balance: %1</source>
      <translation>
Баланс: %1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1452" />
      <source>
Purpose: %1</source>
      <translation>
Назначение: %1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1467" />
      <location filename="../src/settingspage.cpp" line="2182" />
      <location filename="../src/settingspage.cpp" line="2459" />
      <location filename="../src/settingspage.cpp" line="2972" />
      <location filename="../src/settingspage.cpp" line="3062" />
      <source>Cancel</source>
      <translation>Отмена</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1537" />
      <source>Delete profile "%1"?</source>
      <translation>Удалить профиль "%1"?</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1539" />
      <source>Delete selected profiles (%1)?

%2</source>
      <translation>Удалить выбранные профили (%1)?

%2</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1544" />
      <source>

Live workers of the current project with these models will be removed. Worker presets that reference these profiles are kept and marked with a missing profile until you choose another one.</source>
      <translation>

Живые воркеры текущего проекта с этими моделями будут удалены. Пресеты воркеров, которые ссылаются на эти профили, сохраняются и помечаются как имеющие отсутствующий профиль, пока вы не выберете другой.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1550" />
      <source>

Live workers: %1.</source>
      <translation>

Живые воркеры: %1.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1553" />
      <source>

The last profile cannot be deleted.</source>
      <translation>

Последний профиль удалить нельзя.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1555" />
      <source>Delete model profile</source>
      <translation>Удаление профиля модели</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1676" />
      <source>empty</source>
      <translation>пусто</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1676" />
      <source>set</source>
      <translation>задано</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1683" />
      <source>no model set</source>
      <translation>модель не задана</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1689" />
      <source>%1 tokens (from API /models)</source>
      <translation>%1 токенов (из API /models)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1690" />
      <source>%1 tokens (estimate: API does not report the window size)</source>
      <translation>%1 токенов (оценка: API не сообщает размер окна)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1695" />
      <source>API address</source>
      <translation>адрес API</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1696" />
      <source>model</source>
      <translation>модель</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1697" />
      <source>Token</source>
      <translation>Токен</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1698" />
      <location filename="../src/settingspage.cpp" line="1741" />
      <source>API task class</source>
      <translation>Класс задачи API</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1699" />
      <source>Model purpose</source>
      <translation>Назначение модели</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1700" />
      <source>balance URL</source>
      <translation>URL баланса</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1701" />
      <source>balance JSON path</source>
      <translation>JSON путь баланса</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1703" />
      <source>Request path</source>
      <translation>Путь запроса</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1705" />
      <source>Task status path</source>
      <translation>Путь статуса задачи</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1707" />
      <source>Model catalog</source>
      <translation>Каталог моделей</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1710" />
      <source>function call limit</source>
      <translation>лимит вызовов функций</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1712" />
      <source>Context cap</source>
      <translation>Потолок контекста</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1713" />
      <source>Window %1</source>
      <translation>Окно %1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1739" />
      <source>Worker type</source>
      <translation>Класс задач API</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1740" />
      <location filename="../src/settingspage.cpp" line="1965" />
      <source>Model profile</source>
      <translation>Профиль модели</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1745" />
      <location filename="../src/settingspage.cpp" line="2260" />
      <source>Specialization</source>
      <translation>Специализация</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1746" />
      <source>not set</source>
      <translation>не задано</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1748" />
      <source>%1 from the list</source>
      <translation>%1 из списка</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1749" />
      <source>all built-in</source>
      <translation>все встроенные</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1750" />
      <source>Tools</source>
      <translation>Инструменты</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1794" />
      <location filename="../src/settingspage.cpp" line="1812" />
      <source>No profiles selected.</source>
      <translation>Профили не выделены.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1830" />
      <location filename="../src/settingspage.cpp" line="1848" />
      <source>No workers selected.</source>
      <translation>Воркеры не выделены.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2000" />
      <source>empty = standard path of the task class; otherwise a path from the API address or a full URL</source>
      <translation>пусто = стандартный путь класса задач; иначе путь от адреса API или полный URL</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2002" />
      <source>Where to send the generation request. Needed when the provider has a non-standard path.</source>
      <translation>Куда слать запрос генерации. Нужно, если у провайдера нестандартный путь.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2005" />
      <source>empty = link from the response or /tasks/{id}; template with {id}</source>
      <translation>пусто = ссылка из ответа или /tasks/{id}; шаблон с {id}</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2007" />
      <source>Polling an async task. {id} is replaced with the id from the response.</source>
      <translation>Опрос асинхронной задачи. {id} заменяется на идентификатор из ответа.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2010" />
      <source>empty = /models; catalog with the model parameter schema</source>
      <translation>пусто = /models; каталог со схемой параметров моделей</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2012" />
      <source>Where to get allowed model parameters and their values for workers.</source>
      <translation>Откуда брать допустимые параметры модели и их значения для воркеров.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2015" />
      <source>JSON object added to every generation request: {"key": value}</source>
      <translation>JSON-объект, добавляемый к каждому запросу генерации: {"key": value}</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2017" />
      <source>Constant request fields for this model. Fields from the worker task take priority.</source>
      <translation>Постоянные поля запроса для этой модели. Поля из задачи воркера имеют приоритет.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2031" />
      <location filename="../src/settingspage.cpp" line="2048" />
      <source>0 — full model window. You can set an exact number, including one equal to the window. Otherwise history is compressed earlier, at this cap.</source>
      <translation>0 — полное окно модели. Можно задать точное число, в том числе равное окну. Иначе история сжимается раньше, на этом пороге.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2035" />
      <source>Use the window size obtained from API /models.</source>
      <translation>Брать размер окна из API /models.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2058" />
      <source>The API did not report the window size. Set the context cap as a number.</source>
      <translation>API не сообщил размер окна. Укажите потолок контекста числом.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2107" />
      <source>From preset…</source>
      <translation>Из пресета…</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2128" />
      <location filename="../src/settingspage.cpp" line="2418" />
      <source>Do not copy</source>
      <translation>Не копировать</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2155" />
      <location filename="../src/settingspage.cpp" line="2446" />
      <source>Based on:</source>
      <translation>На основе:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2165" />
      <source>Request path:</source>
      <translation>Путь запроса:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2166" />
      <source>Task status path:</source>
      <translation>Путь статуса задачи:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2167" />
      <source>Model catalog:</source>
      <translation>Каталог моделей:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2168" />
      <source>Extra request fields:</source>
      <translation>Дополнительные поля запроса:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2193" />
      <source>A JSON object of the form {"key": value} is required.
%1</source>
      <translation>Нужен объект JSON вида {"key": value}.
%1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2239" />
      <source>New worker</source>
      <translation>Новый воркер</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2239" />
      <source>worker</source>
      <translation>воркер</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2256" />
      <location filename="../src/settingspage.cpp" line="2439" />
      <source>profile not found</source>
      <translation>профиль не найден</translation>
    </message>
    <message>
      <source>profile not found: %1</source>
      <translation>профиль не найден: %1</translation>
    </message>
    <message>
      <source>The model profile "%1" was deleted or renamed. The preset is kept; open it and choose another profile.</source>
      <translation>Профиль модели "%1" удалён или переименован. Пресет сохранён; откройте его и выберите другой профиль.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2262" />
      <source>briefly: 3D models, office documents, …</source>
      <translation>кратко: 3D-модели, офисные документы, …</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2288" />
      <source>Check or uncheck all in this section. The arrow collapses the section.</source>
      <translation>Отметить все или снять все в этом разделе. Стрелка сворачивает раздел.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2303" />
      <source>Decisions class only</source>
      <translation>Только класс Decisions</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2352" />
      <source>Built-in</source>
      <translation>Стандартные</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2730" />
      <source>Theme:</source>
      <translation>Тема:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2741" />
      <source>Text color</source>
      <translation>Цвет текста</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2751" />
      <source>Background color</source>
      <translation>Цвет фона</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2761" />
      <source>Panel color</source>
      <translation>Цвет панелей</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2771" />
      <source>Accent color</source>
      <translation>Цвет акцента</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2781" />
      <source>User message color</source>
      <translation>Цвет сообщений пользователя</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2791" />
      <source>Assistant message color</source>
      <translation>Цвет сообщений ассистента</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2801" />
      <source>Other message color</source>
      <translation>Цвет прочих сообщений</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2902" />
      <location filename="../src/settingspage.cpp" line="2979" />
      <location filename="../src/settingspage.cpp" line="2985" />
      <location filename="../src/settingspage.cpp" line="2995" />
      <location filename="../src/settingspage.cpp" line="3058" />
      <source>MCP server</source>
      <translation>Сервер MCP</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2926" />
      <source>Enabled</source>
      <translation>Включён</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2932" />
      <source>Command:</source>
      <translation>Переменные среды:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2933" />
      <source>Arguments:</source>
      <translation>Аргументы:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2934" />
      <source>Working directory:</source>
      <translation>Рабочая папка:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2935" />
      <source>Environment variables:</source>
      <translation>Переменные окружения:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2939" />
      <source>Address:</source>
      <translation>Заголовки:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2940" />
      <source>Headers:</source>
      <translation>Заголовки:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2943" />
      <source>Program and arguments for stdio. On Windows use npx.cmd for npm. Each environment variable is a KEY=value line. HTTP headers are one "Name: value" per line.</source>
      <translation>Программа и аргументы для stdio. В Windows для npm используйте npx.cmd. Каждая переменная окружения — строка KEY=value. HTTP-заголовки — по одному "Name: value" на строку.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2959" />
      <source>Name:</source>
      <translation>Транспорт:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2960" />
      <source>Transport:</source>
      <translation>Транспорт:</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2979" />
      <source>Specify a name.</source>
      <translation>Укажите имя.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2985" />
      <source>Specify a command.</source>
      <translation>Укажите команду.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2996" />
      <source>Specify an http or https address.</source>
      <translation>Укажите адрес http или https.</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="3059" />
      <source>Delete MCP server "%1"?</source>
      <translation>Удалить MCP-сервер "%1"?</translation>
    </message>
    <message>
      <source>Extra request fields</source>
      <translation>дополнительные поля запроса</translation>
    </message>
    <message>
      <source>Balance JSON path</source>
      <translation>JSON путь баланса</translation>
    </message>
    <message>
      <source>Balance URL</source>
      <translation>URL баланса</translation>
    </message>
    <message>
      <source>Function call limit</source>
      <translation>лимит вызовов функций</translation>
    </message>
    <message>
      <source>Image</source>
      <translation>Изображение</translation>
    </message>
    <message>
      <source>Model</source>
      <translation>Модель</translation>
    </message>
    <message>
      <source>Profile name</source>
      <translation>Имя профиля</translation>
    </message>
    <message>
      <source>Hot keys</source>
      <translation>Горячие клавиши</translation>
    </message>
    <message>
      <source>Reset all</source>
      <translation>Сбросить все</translation>
    </message>
    <message>
      <source>Not assigned</source>
      <translation>Не назначено</translation>
    </message>
    <message>
      <source>Change…</source>
      <translation>Изменить…</translation>
    </message>
    <message>
      <source>Press the combination after the button is clicked.</source>
      <translation>Нажмите сочетание после нажатия кнопки.</translation>
    </message>
    <message>
      <source>Reset</source>
      <translation>Сбросить</translation>
    </message>
    <message>
      <source>Default: %1</source>
      <translation>По умолчанию: %1</translation>
    </message>
    <message>
      <source>Press the combination…</source>
      <translation>Нажмите сочетание…</translation>
    </message>
    <message>
      <source>Esc cancels the input, Delete clears the combination.</source>
      <translation>Esc отменяет ввод, Delete снимает сочетание.</translation>
    </message>
    <message>
      <source>Back to the default combination of the program.</source>
      <translation>Вернуть сочетание по умолчанию для программы.</translation>
    </message>
    <message>
      <source>A combination needs Ctrl, Alt or a function key, and it must not be one that the text fields and the terminal use.</source>
      <translation>В сочетании нужен Ctrl, Alt или функциональная клавиша, и оно не должно совпадать с теми, что используют поля ввода и терминал.</translation>
    </message>
    <message>
      <source>The combination %1 is used by the text fields.</source>
      <translation>Сочетание %1 используют поля ввода.</translation>
    </message>
    <message>
      <source>The combination %1 is already assigned to “%2”. Change it too?</source>
      <translation>Сочетание %1 уже назначено действию «%2». Изменить и его?</translation>
    </message>
    <message>
      <source>Yes — “%1” gets the combination and the input goes on with “%2”.</source>
      <translation>Да — сочетание получает «%1», а ввод продолжается для «%2».</translation>
    </message>
    <message>
      <source>Worker</source>
      <translation>Воркер</translation>
    </message>
    <message>
      <source>Local launch</source>
      <translation>Запуск локальных моделей</translation>
    </message>
    <message>
      <source>Auto (GPU when available)</source>
      <translation>Авто (GPU, если доступно)</translation>
    </message>
    <message>
      <source>Processor only</source>
      <translation>Только процессор</translation>
    </message>
    <message>
      <source>GPU only</source>
      <translation>Только GPU</translation>
    </message>
    <message>
      <source>Auto uses the GPU build of llama.cpp when a Vulkan video card is found and the model fits into its video memory; otherwise the model runs on the processor. GPU only reports the reason when the GPU cannot be used.</source>
      <translation>Авто: используется GPU-сборка llama.cpp, если найдена видеокарта с Vulkan и модель помещается в её видеопамять; иначе модель считается на процессоре. Только GPU: если GPU использовать нельзя, пользователь получает причину.</translation>
    </message>
    <message>
      <source>GPU build: not installed</source>
      <translation>GPU-сборка: не установлена</translation>
    </message>
    <message>
      <source>GPU: not found</source>
      <translation>GPU: не найдена</translation>
    </message>
    <message>
      <source>GPU: ready, video memory %1 MB</source>
      <translation>GPU: готова, видеопамять %1 МБ</translation>
    </message>
    <message>
      <source>unknown</source>
      <translation>неизвестно</translation>
    </message>
    <message>
      <source>%1

%2

License: %3
%4

Accept the license and download the model?</source>
      <translation>%1

%2

Лицензия: %3
%4

Принять лицензию и скачать модель?</translation>
    </message>
    <message>
      <source>Blitz project root preset:</source>
      <translation>Пресет главного воркера блиц-проекта:</translation>
    </message>
    <message>
      <source>Executor preset for the main worker of a blitz project. Only an executor preset can be selected; "Same as root preset" keeps the ordinary root executor preset.</source>
      <translation>Пресет исполнителя для главного воркера блиц-проекта. Выбрать можно только пресет исполнителя; «Как у корневого пресета» сохраняет обычный пресет корневого исполнителя.</translation>
    </message>
    <message>
      <source>Same as root preset</source>
      <translation>Как у корневого пресета</translation>
    </message>
    <message>
      <source>preset not found: %1</source>
      <translation>пресет не найден: %1</translation>
    </message>
  </context>
  <context>
    <name>ModelStore</name>
    <message>
      <source>The license text of the model %1 is missing (looked in config/licenses).</source>
      <translation>Текст лицензии модели %1 не найден (искали в config/licenses).</translation>
    </message>
    <message>
      <source>The model is not downloaded yet.</source>
      <translation>Модель ещё не скачана.</translation>
    </message>
    <message>
      <source>Unknown local model: %1</source>
      <translation>Неизвестная локальная модель: %1</translation>
    </message>
    <message>
      <source>The model %1 is already being downloaded.</source>
      <translation>Модель %1 уже скачивается.</translation>
    </message>
    <message>
      <source>The model %1 is already downloaded.</source>
      <translation>Модель %1 уже скачана.</translation>
    </message>
    <message>
      <source>Cannot create the model folder: %1</source>
      <translation>Не удалось создать папку модели: %1</translation>
    </message>
    <message>
      <source>the server answered with status %1</source>
      <translation>сервер ответил со статусом %1</translation>
    </message>
    <message>
      <source>the file is %1 bytes, expected %2</source>
      <translation>файл имеет размер %1 байт, ожидалось %2</translation>
    </message>
    <message>
      <source>cannot read %1</source>
      <translation>не удалось прочитать %1</translation>
    </message>
    <message>
      <source>cannot hash %1</source>
      <translation>не удалось вычислить хеш %1</translation>
    </message>
    <message>
      <source>sha256 mismatch: got %1, expected %2</source>
      <translation>несовпадение sha256: получено %1, ожидалось %2</translation>
    </message>
    <message>
      <source>cannot rename %1 to %2</source>
      <translation>не удалось переименовать %1 в %2</translation>
    </message>
    <message>
      <source>The model %1 is still being downloaded.</source>
      <translation>Модель %1 ещё скачивается.</translation>
    </message>
    <message>
      <source>The model %1 is not downloaded.</source>
      <translation>Модель %1 не скачана.</translation>
    </message>
    <message>
      <source>Cannot remove the model folder: %1</source>
      <translation>Не удалось удалить папку модели: %1</translation>
    </message>
  </context>
  <context>
    <name>SpeechInput</name>
    <message>
      <location filename="../src/speechinput.cpp" line="300" />
      <location filename="../src/speechinput.cpp" line="409" />
      <location filename="../src/speechinput.cpp" line="818" />
      <source>Speech recognition is unavailable: the local Vosk library is missing.</source>
      <translation>Распознавание речи недоступно: нет локальной библиотеки Vosk.</translation>
    </message>
    <message>
      <location filename="../src/speechinput.cpp" line="390" />
      <location filename="../src/speechinput.cpp" line="403" />
      <location filename="../src/speechinput.cpp" line="822" />
      <source>No recognition model for language %1. Put it in %2.</source>
      <translation>Нет модели распознавания для языка %1. Положите её в %2.</translation>
    </message>
    <message>
      <location filename="../src/speechinput.cpp" line="566" />
      <location filename="../src/speechinput.cpp" line="735" />
      <location filename="../src/speechinput.cpp" line="750" />
      <location filename="../src/speechinput.cpp" line="782" />
      <source>Microphone not found.</source>
      <translation>Микрофон не найден.</translation>
    </message>
    <message>
      <location filename="../src/speechinput.cpp" line="576" />
      <location filename="../src/speechinput.cpp" line="605" />
      <location filename="../src/speechinput.cpp" line="620" />
      <location filename="../src/speechinput.cpp" line="647" />
      <location filename="../src/speechinput.cpp" line="754" />
      <source>Failed to open the microphone.</source>
      <translation>Не удалось открыть микрофон.</translation>
    </message>
  </context>
  <context>
    <name>TeamSchemaDialog</name>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="451" />
      <location filename="../src/teamschemaeditor.cpp" line="670" />
      <source>Team schema</source>
      <translation>Схема команды</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="465" />
      <location filename="../src/teamschemaeditor.cpp" line="466" />
      <location filename="../src/teamschemaeditor.cpp" line="482" />
      <location filename="../src/teamschemaeditor.cpp" line="698" />
      <location filename="../src/teamschemaeditor.cpp" line="1048" />
      <source>Executor</source>
      <translation>Исполнитель</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="467" />
      <source>Receives the request and does the work itself. Spawns children only when a different context or modality is needed.</source>
      <translation>Получает задачу и выполняет работу сам. Создаёт дочерних только когда нужен другой контекст или другая модальность.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="483" />
      <location filename="../src/teamschemaeditor.cpp" line="697" />
      <source>Tool</source>
      <translation>Инструмент</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="490" />
      <source>Add</source>
      <translation>Добавить</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="495" />
      <source>From file…</source>
      <translation>Из файла…</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="508" />
      <source>What this worker should do</source>
      <translation>Что должен делать этот воркер</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="522" />
      <source>Worker:</source>
      <translation>Назначение:</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="523" />
      <source>Purpose:</source>
      <translation>Назначение:</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="543" />
      <location filename="../src/teamschemaeditor.cpp" line="798" />
      <source>Insert into request</source>
      <translation>Вставить в запрос</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="547" />
      <source>Cancel</source>
      <translation>Отмена</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="662" />
      <source>Load schema</source>
      <translation>Загрузить схему</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="664" />
      <source>Team schema (*.json);;All files (*.*)</source>
      <translation>Схема команды (*.json);;Все файлы (*.*)</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="671" />
      <source>Could not read the schema from the file.</source>
      <translation>Не удалось прочитать схему из файла.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="673" />
      <source>OK</source>
      <translation>ОК</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="798" />
      <source>Save</source>
      <translation>Сохранить</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1017" />
      <source>No workers in the project settings</source>
      <translation>В настройках проекта нет воркеров</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1023" />
      <source>not in the project settings</source>
      <translation>нет в настройках проекта</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1028" />
      <source>Choose a worker</source>
      <translation>Выберите воркера</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1324" />
      <source>root executor</source>
      <translation>корневой исполнитель</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1326" />
      <location filename="../src/teamschemaeditor.cpp" line="1415" />
      <location filename="../src/teamschemaeditor.cpp" line="1433" />
      <source>Team schema.</source>
      <translation>Схема команды.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1328" />
      <source>Create tools via create_tool. The rest — via delegate_task, the parent is listed below. Pass the specified preset_id to every call.</source>
      <translation>Инструменты создавайте через create_tool. Остальное — через delegate_task, родитель указан ниже. Передавайте указанный preset_id в каждый вызов.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1335" />
      <source>Comment to the root executor: %1</source>
      <translation>Комментарий корневому исполнителю: %1</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1347" />
      <source>not specified</source>
      <translation>не указано</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1355" />
      <source>Tool «%1». Shared, outside the relation tree. Purpose: %2.</source>
      <translation>Инструмент «%1». Общий, вне дерева связей. Назначение: %2.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1360" />
      <source>Tool «%1» (preset_id=%2). Shared, outside the relation tree. Purpose: %3.</source>
      <translation>Инструмент «%1» (preset_id=%2). Общий, вне дерева связей. Назначение: %3.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1366" />
      <source>%1 «%2». Parent: %3. Purpose: %4.</source>
      <translation>%1 «%2». Родитель: %3. Назначение: %4.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1371" />
      <source>%1 «%2» (preset_id=%3). Parent: %4. Purpose: %5.</source>
      <translation>%1 «%2» (preset_id=%3). Родитель: %4. Назначение: %5.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1378" />
      <source>The schema is mandatory for every worker, not only the root. Each one follows its own node and does not take another's role. Children already receive the schema: do not paste it as text into delegate_task.</source>
      <translation>Схема обязательна для каждого воркера, не только для корневого. Каждый идёт по своему узлу и не берёт чужую роль. Дочерние уже получают схему: не вставляйте её текстом в delegate_task.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1383" />
      <location filename="../src/teamschemaeditor.cpp" line="1416" />
      <location filename="../src/teamschemaeditor.cpp" line="1434" />
      <source>End of team schema.</source>
      <translation>Конец схемы команды.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1412" />
      <location filename="../src/teamschemaeditor.cpp" line="1430" />
      <source>Mandatory team schema (do not change).</source>
      <translation>Конец обязательной схемы.</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1413" />
      <location filename="../src/teamschemaeditor.cpp" line="1431" />
      <source>End of mandatory schema.</source>
      <translation>Конец обязательной схемы.</translation>
    </message>
  </context>
  <context>
    <name>UpdateChecker</name>
    <message>
      <location filename="../src/updatechecker.cpp" line="291" />
      <location filename="../src/updatechecker.cpp" line="433" />
      <source>Failed to install the update.</source>
      <translation>Не удалось установить обновление.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="308" />
      <location filename="../src/updatechecker.cpp" line="430" />
      <source>Update canceled.</source>
      <translation>Обновление отменено.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="401" />
      <location filename="../src/updatechecker.cpp" line="411" />
      <location filename="../src/updatechecker.cpp" line="848" />
      <source>Failed to launch the installer: %1</source>
      <translation>Не удалось запустить установщик: %1</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="523" />
      <source>Checking for updates…</source>
      <translation>Проверяю обновления…</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="701" />
      <source>Your version is up to date!</source>
      <translation>Ваша версия программы самая новая!</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="720" />
      <location filename="../src/updatechecker.cpp" line="736" />
      <location filename="../src/updatechecker.cpp" line="865" />
      <location filename="../src/updatechecker.cpp" line="926" />
      <source>Update check failed.</source>
      <translation>Проверка обновления не удалась.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="744" />
      <location filename="../src/updatechecker.cpp" line="1102" />
      <location filename="../src/updatechecker.cpp" line="1135" />
      <source>Update</source>
      <translation>Обновление</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="744" />
      <source>Version %1 found. Download and install?</source>
      <translation>Найдена версия %1. Скачать и установить?</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="745" />
      <source>Version %1 is available. Download and install?</source>
      <translation>Доступна версия %1. Скачать и установить?</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="787" />
      <location filename="../src/updatechecker.cpp" line="925" />
      <source>The server did not return an installer file.</source>
      <translation>Сервер не отдал файл установщика.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="795" />
      <location filename="../src/updatechecker.cpp" line="811" />
      <source>The downloaded file size does not match the server response.</source>
      <translation>Загруженный файл не совпал по размеру с ответом сервера.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="803" />
      <source>Failed to save the installer.</source>
      <translation>Не удалось сохранить установщик.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="869" />
      <source>Failed to download the update: %1</source>
      <translation>Не удалось скачать обновление: %1</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="870" />
      <source>Failed to check for updates: %1</source>
      <translation>Не удалось проверить обновления: %1</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="885" />
      <source>Failed to download the update: timed out.</source>
      <translation>Не удалось скачать обновление: таймаут.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="886" />
      <source>Failed to check for updates: timed out.</source>
      <translation>Не удалось проверить обновления: таймаут.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="911" />
      <source>The installer file is not on the website yet.</source>
      <translation>На сайте ещё нет файла установщика.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="913" />
      <source>The server rejected the request parameters.</source>
      <translation>Сервер не принял параметры запроса.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="915" />
      <source>Unknown program name.</source>
      <translation>Неизвестное имя программы.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="917" />
      <source>Unknown system.</source>
      <translation>Неизвестная система.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="919" />
      <source>No build for this architecture.</source>
      <translation>Нет сборки для этой разрядности.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="921" />
      <source>The server rejected the version number.</source>
      <translation>Сервер не принял номер версии.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="929" />
      <source>Failed to download the update (%1).</source>
      <translation>Не удалось скачать обновление (%1).</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="930" />
      <source>Update check failed (%1).</source>
      <translation>Не удалось проверить обновления (%1).</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1043" />
      <source>Downloading update…</source>
      <translation>Загрузка обновления…</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1106" />
      <location filename="../src/updatechecker.cpp" line="1141" />
      <source>OK</source>
      <translation>ОК</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1122" />
      <source>Yes</source>
      <translation>Да</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1123" />
      <source>No</source>
      <translation>Нет</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1137" />
      <source>Enter the password to install the update.</source>
      <translation>Введите пароль для установки обновления.</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1142" />
      <source>Cancel</source>
      <translation>Отмена</translation>
    </message>
  </context>
  <context>
    <name>UsageStatsWidget</name>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="14" />
      <source>Executor</source>
      <translation>Исполнитель</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="18" />
      <source>Executors</source>
      <translation>Исполнители</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="20" />
      <source>Tools</source>
      <translation>Инструменты</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="22" />
      <source>Other</source>
      <translation>Другое</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="162" />
      <source>Requests</source>
      <translation>Запросы</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="163" />
      <source>Prompt</source>
      <translation>Промпт</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="164" />
      <source>Completion</source>
      <translation>Ответ модели</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="165" />
      <source>Total</source>
      <translation>Всего</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="198" />
      <source>Token mix</source>
      <translation>Состав токенов</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="243" />
      <source>prompt %1  ·  completion %2  ·  prefix cache %3%</source>
      <translation>prompt %1  ·  completion %2  ·  кеш префикса %3%</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="253" />
      <source>By role</source>
      <translation>По ролям</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="269" />
      <source>No data yet</source>
      <translation>Пока нет данных</translation>
    </message>
  </context>
  <context>
    <name>Worker</name>
    <message>
      <location filename="../src/worker.cpp" line="613" />
      <source>Tool</source>
      <translation>Инструмент</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="617" />
      <source>Executor</source>
      <translation>Исполнитель</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="638" />
      <source>User</source>
      <translation>Пользователь</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1184" />
      <source>Subtree budget exhausted.
Tool batches: %1 / %2. Time: ≈%3 / %4 min.
Reset the limits (+%5 batches, +%6 min) and continue creating children?</source>
      <translation>Бюджет поддерева исчерпан.
Пакеты инструментов: %1 / %2. Время: ≈%3 / %4 мин.
Сбросить лимиты (+%5 пакетов, +%6 мин) и продолжить создание дочерних?</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1384" />
      <source>worker stopped</source>
      <translation>воркер остановлен</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1430" />
      <source>worker stopped, work ended</source>
      <translation>воркер остановлен, работа прекращена</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1626" />
      <source>Report sent to %1: %2 characters.</source>
      <translation>Отчёт отправлен %1: %2 символов.</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2712" />
      <source>The child worker ended its turn and did not send a report to the parent (complete_task was not called).
Continue working or finish the task?</source>
      <translation>Дочерний воркер завершил ход и не отправил отчёт родителю (complete_task не вызывался).
Продолжить работу или завершить задачу?</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2726" />
      <source>The worker is waiting for your approval to call a function.</source>
      <translation>Воркер ждёт вашего подтверждения на вызов функции.</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2728" />
      <source>The worker is waiting for a decision: continue after the error.</source>
      <translation>Воркер ждёт решения: продолжить после ошибки.</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2746" />
      <source>The worker is waiting for reports from child workers, but they are not working.</source>
      <translation>Воркер ждёт отчётов от дочерних воркеров, а они не работают.</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2753" />
      <source>Continue working or finish the task?</source>
      <translation>Продолжить работу или завершить задачу?</translation>
    </message>
    <message>
      <source>The agent is still busy after waiting; nothing was sent.</source>
      <translation>Агент всё ещё занят после ожидания; ничего не отправлено.</translation>
    </message>
  </context>
  <context>
    <name>WorkerGraphWidget</name>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="61" />
      <source>worker</source>
      <translation>воркер</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="64" />
      <location filename="../src/workergraphwidget.cpp" line="364" />
      <source>Tool</source>
      <translation>Инструмент</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="68" />
      <location filename="../src/workergraphwidget.cpp" line="368" />
      <source>Executor</source>
      <translation>Исполнитель</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="70" />
      <location filename="../src/workergraphwidget.cpp" line="370" />
      <source> · interlocutor</source>
      <translation> · собеседник</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="72" />
      <location filename="../src/workergraphwidget.cpp" line="372" />
      <source> · group</source>
      <translation> · группа</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="74" />
      <source> · </source>
      <translation> · </translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="85" />
      <source>running</source>
      <translation>выполняется</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="87" />
      <source>waiting for approval</source>
      <translation>ждёт разрешения</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="89" />
      <source>waiting for children</source>
      <translation>ждёт детей</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="91" />
      <source>waiting to continue</source>
      <translation>ждёт продолжения</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="93" />
      <source>completed</source>
      <translation>завершён</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="95" />
      <source>Error</source>
      <translation>Ошибка</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="97" />
      <source>queued</source>
      <translation>в очереди</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="100" />
      <source>idle</source>
      <translation>ожидает</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="147" />
      <location filename="../src/workergraphwidget.cpp" line="677" />
      <source>Mouse wheel — zoom, drag — pan, 0 — reset</source>
      <translation>Колёсико мыши — масштаб, перетаскивание — сдвиг, 0 — сброс</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="285" />
      <source>Tools</source>
      <translation>Инструменты</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="387" />
      <source>model: %1</source>
      <translation>модель: %1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="394" />
      <source>busy</source>
      <translation>Занят</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="394" />
      <source>free</source>
      <translation>Свободен</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="397" />
      <source>, queued: %1</source>
      <translation>, в очереди: %1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="414" />
      <source>Profile: %1</source>
      <translation>Профиль: %1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="424" />
      <source>waiting for: %1</source>
      <translation>ждёт: %1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="424" />
      <source>, </source>
      <translation>, </translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="544" />
      <source>Model profile</source>
      <translation>Профиль модели</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="553" />
      <source>(no profiles in settings)</source>
      <translation>(нет профилей в настройках)</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="577" />
      <source>Interrupt worker</source>
      <translation>Прервать воркер</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="580" />
      <source>Send report to parent</source>
      <translation>Отправить отчёт родителю</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="585" />
      <source>Delete tool</source>
      <translation>Удалить инструмент</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="595" />
      <source>Delete worker</source>
      <translation>Удалить воркера</translation>
    </message>
    <message>
      <source>error</source>
      <translation>ошибка</translation>
    </message>
    <message>
      <source>Worker</source>
      <translation>Воркер</translation>
    </message>
  </context>
  <context>
    <name>WorkerManager</name>
    <message>
      <location filename="../src/workermanager.cpp" line="1068" />
      <source>Worker %1</source>
      <translation>Воркер-%1</translation>
    </message>
    <message>
      <location filename="../src/workermanager.cpp" line="1614" />
      <location filename="../src/workermanager.cpp" line="1732" />
      <source>Group</source>
      <translation>Группа</translation>
    </message>
  </context>
  <context>
    <name>AboutDialog</name>
    <message>
      <source>About</source>
      <translation>О программе</translation>
    </message>
    <message>
      <source>Version %1</source>
      <translation>Версия %1</translation>
    </message>
    <message>
      <source>Built: %1</source>
      <translation>Сборка: %1</translation>
    </message>
    <message>
      <source>Check for updates</source>
      <translation>Проверить обновления</translation>
    </message>
    <message>
      <source>Copy version info</source>
      <translation>Скопировать сведения о версии</translation>
    </message>
    <message>
      <source>Copied</source>
      <translation>Скопировано</translation>
    </message>
    <message>
      <source>Checking for updates…</source>
      <translation>Проверяю обновления…</translation>
    </message>
    <message>
      <source>© %1 %2. All rights reserved. · %3</source>
      <translation>© %1 %2. Все права защищены. · %3</translation>
    </message>
  </context>
  <context>
    <name>AppLocale</name>
    <message>
      <source>Dark</source>
      <translation>Тёмная тема</translation>
    </message>
    <message>
      <source>Light</source>
      <translation>Светлая тема</translation>
    </message>
  </context>
  <context>
    <name>ToolCatalog</name>
    <message>
      <location filename="../src/toolcatalog.cpp" line="414" />
      <source>Launch browser</source>
      <translation>Запуск браузера</translation>
    </message>
    <message>
      <location filename="../src/toolcatalog.cpp" line="423" />
      <source>Browser status</source>
      <translation>Состояние браузера</translation>
    </message>
    <message>
      <location filename="../src/toolcatalog.cpp" line="428" />
      <source>Open page</source>
      <translation>Открыть страницу</translation>
    </message>
    <message>
      <location filename="../src/toolcatalog.cpp" line="433" />
      <source>Page screenshot</source>
      <translation>Снимок страницы</translation>
    </message>
    <message>
      <location filename="../src/toolcatalog.cpp" line="439" />
      <source>Close browser</source>
      <translation>Закрыть браузер</translation>
    </message>
    <message>
      <source>Attach to a browser</source>
      <translation>Подключение к браузеру</translation>
    </message>
    <message>
      <source>Open tabs</source>
      <translation>Открытые вкладки</translation>
    </message>
    <message>
      <source>Page structure</source>
      <translation>Структура страницы</translation>
    </message>
    <message>
      <source>Page text</source>
      <translation>Текст страницы</translation>
    </message>
    <message>
      <source>Computed style</source>
      <translation>Вычисленный стиль</translation>
    </message>
    <message>
      <source>Evaluate in page</source>
      <translation>Выполнить на странице</translation>
    </message>
    <message>
      <source>Console lines</source>
      <translation>Строки консоли</translation>
    </message>
    <message>
      <source>Network requests</source>
      <translation>Сетевые запросы</translation>
    </message>
    <message>
      <source>Click the node</source>
      <translation>Клик по узлу</translation>
    </message>
    <message>
      <source>Starts a headless Chromium-based browser with the DevTools port open and returns the endpoint. One browser serves the whole program: a second call returns the running process. The browser is found by the browser/path setting, the UNIQUE_BROWSER variable, or the usual folders of Chrome, Edge, Chromium, Brave, Vivaldi, Opera and Yandex Browser.</source>
      <translation>Запускает браузер на Chromium без окна с открытым портом DevTools и возвращает адрес подключения. Один браузер обслуживает всю программу: повторный вызов возвращает уже запущенный процесс. Браузер ищется по настройке browser/path, переменной UNIQUE_BROWSER или в обычных папках Chrome, Edge, Chromium, Brave, Vivaldi, Opera и Яндекс.Браузера.</translation>
    </message>
    <message>
      <source>Connects to a browser that is already running with --remote-debugging-port and a separate --user-data-dir, and switches to the tab named by target. Nothing is started; the process stays foreign.</source>
      <translation>Подключается к уже запущенному браузеру с --remote-debugging-port и отдельным --user-data-dir и переключается на вкладку, указанную в target. Ничего не запускается; процесс остаётся чужим.</translation>
    </message>
    <message>
      <source>Lists the open tabs of the connected browser with id, kind, title, address and the chosen one.</source>
      <translation>Показывает открытые вкладки подключённого браузера: id, вид, заголовок, адрес и какая выбрана.</translation>
    </message>
    <message>
      <source>Reports whether the headless browser runs, its family, executable, DevTools port, endpoint, profile folder, version and the pages that are open.</source>
      <translation>Сообщает, запущен ли браузер без окна: его семейство, исполняемый файл, порт DevTools, адрес подключения, папку профиля, версию и открытые страницы.</translation>
    </message>
    <message>
      <source>Opens an address in the headless browser and waits for the load event. A local page (file:///, localhost, 127.0.0.1) opens at once; an outside address needs the user's confirmation, like a web search. Returns the final address and the page title.</source>
      <translation>Открывает адрес в браузере без окна и ждёт события загрузки. Локальная страница (file:///, localhost, 127.0.0.1) открывается сразу; внешний адрес требует подтверждения пользователя, как поиск в интернете. Возвращает итоговый адрес и заголовок страницы.</translation>
    </message>
    <message>
      <source>Saves a PNG of the open page; full_page also captures the part below the viewport. The file goes to the given project path, otherwise to ___project___/tmp. The browser has to be running: call browser_open first.</source>
      <translation>Сохраняет PNG открытой страницы; full_page захватывает и часть ниже видимой области. Файл кладётся по указанному пути проекта, иначе в ___project___/tmp. Браузер должен быть запущен: сначала вызовите browser_open.</translation>
    </message>
    <message>
      <source>Closes the headless browser and deletes its throwaway profile. Safe to call when the browser is already closed.</source>
      <translation>Закрывает браузер без окна и удаляет его временный профиль. Безопасно вызывать, когда браузер уже закрыт.</translation>
    </message>
    <message>
      <source>Shows the structure of the open page: a compact tag tree with id and classes, or the HTML of one node when a selector is given. depth limits the levels.</source>
      <translation>Показывает структуру открытой страницы: компактное дерево тегов с id и классами или HTML одного узла, если задан selector. depth ограничивает число уровней.</translation>
    </message>
    <message>
      <source>Returns the visible text of the page or of one node, cut at 20000 characters with an explicit truncation mark.</source>
      <translation>Возвращает видимый текст страницы или одного узла, обрезанный на 20000 символах с явной пометкой об обрезке.</translation>
    </message>
    <message>
      <source>Returns the computed style of a node as the browser calculates it, plus the bounding box: display, position, size, margins, paddings, fonts, colours, borders, overflow, opacity, z-index and the flex or grid properties of a layout box.</source>
      <translation>Возвращает вычисленный стиль узла так, как его считает браузер, и рамку блока: display, position, размеры, отступы, шрифты, цвета, границы, overflow, opacity, z-index и свойства flex или grid у блока раскладки.</translation>
    </message>
    <message>
      <source>Runs one JavaScript expression in the page with returnByValue and awaitPromise; a thrown error comes back as a short readable line.</source>
      <translation>Выполняет одно выражение JavaScript на странице с returnByValue и awaitPromise; выброшенная ошибка возвращается короткой читаемой строкой.</translation>
    </message>
    <message>
      <source>Returns the console and log lines collected since the page was opened: level, text, source and line. only_errors keeps the errors only.</source>
      <translation>Возвращает строки консоли и журнала, собранные с момента открытия страницы: уровень, текст, источник и строка. only_errors оставляет только ошибки.</translation>
    </message>
    <message>
      <source>Returns the requests of the page: method, address, status, resource type, mime type and size. only_failed keeps failures and 4xx/5xx answers.</source>
      <translation>Возвращает запросы страницы: метод, адрес, статус, тип ресурса, mime-тип и размер. only_failed оставляет сбои и ответы 4xx/5xx.</translation>
    </message>
    <message>
      <source>Scrolls the node into view, clicks its centre, waits and reports the address and the title before and after the click.</source>
      <translation>Прокручивает узел в видимую область, щёлкает по его центру, ждёт и сообщает адрес и заголовок до и после клика.</translation>
    </message>
    <message>
      <source>Read file</source>
      <translation>Чтение файла</translation>
    </message>
    <message>
      <source>Reads project text files. One call can pass several paths. For a long file the first line and the line count are set; the reply hints how to continue reading. mode=outline gives declarations with line ranges, symbol=NAME only the body of one function, since=HASH only what changed since your previous call.</source>
      <translation>Читает текстовые файлы проекта. За один вызов можно передать несколько путей. Для длинного файла задаются первая строка и число строк; ответ подсказывает, как читать дальше. mode=outline отдаёт объявления с диапазонами строк, symbol=ИМЯ — только тело одной функции, since=ХЭШ — только изменения с прошлого вызова.</translation>
    </message>
    <message>
      <source>List directory</source>
      <translation>Список каталога</translation>
    </message>
    <message>
      <source>Shows the project directory tree as text: two spaces per level, a slash after a folder, a size after a file. depth 1 to 3, at most 200 entries, optional glob such as *.cpp.</source>
      <translation>Показывает дерево каталогов проекта текстом: два пробела на уровень, после папки косая черта, после файла размер. depth от 1 до 3, не больше 200 записей, необязательная маска glob, например *.cpp.</translation>
    </message>
    <message>
      <source>Session state</source>
      <translation>Состояние сессии</translation>
    </message>
    <message>
      <source>Shows the state of the session in one block: how many workers run and wait, the budgets of the tree, and which file each worker holds.</source>
      <translation>Показывает состояние сессии одним блоком: сколько воркеров работает и ждёт, бюджеты дерева и какой файл держит каждый воркер.</translation>
    </message>
    <message>
      <source>Search in project</source>
      <translation>Поиск в проекте</translation>
    </message>
    <message>
      <source>Searches an exact substring across project files. You can set a folder, a name mask (for example *.cpp;*.h) and up to eight patterns at once. Returns up to 200 hits with several lines around. Skips PDF.</source>
      <translation>Ищет точную подстроку по файлам проекта. Можно указать папку, маску имён (например *.cpp;*.h) и до восьми строк сразу. Возвращает до 200 совпадений с несколькими строками вокруг. PDF не просматривает.</translation>
    </message>
    <message>
      <source>Search in files</source>
      <translation>Поиск в файлах</translation>
    </message>
    <message>
      <source>Searches explicitly named files (no more than 32) for an exact substring or a regular expression. The expression is applied to each line separately. Up to 200 hits.</source>
      <translation>Ищет в явно названных файлах (не больше 32) точную подстроку или регулярное выражение. Выражение применяется к каждой строке отдельно. До 200 совпадений.</translation>
    </message>
    <message>
      <source>Create file</source>
      <translation>Создание файла</translation>
    </message>
    <message>
      <source>Creates new text files in the project. One call can pass several path-and-content pairs. A path outside the project needs confirmation. Scratch files go to ___project___/tmp.</source>
      <translation>Создаёт новые текстовые файлы в проекте. За один вызов можно передать несколько пар «путь и содержимое». Путь вне проекта требует подтверждения. Черновики кладутся в ___project___/tmp.</translation>
    </message>
    <message>
      <source>Write file</source>
      <translation>Запись файла</translation>
    </message>
    <message>
      <source>Writes or fully overwrites project text files. Several files in one call. A path outside the project needs confirmation.</source>
      <translation>Записывает или полностью перезаписывает текстовые файлы проекта. Несколько файлов за один вызов. Путь вне проекта требует подтверждения.</translation>
    </message>
    <message>
      <source>Replace in file</source>
      <translation>Замена в файле</translation>
    </message>
    <message>
      <source>Replaces text in one project file: an exact fragment, or a regular expression when regex=true. If the fragment occurs more than once, the file is not changed until replacing all occurrences is enabled. Empty new text deletes the fragment. With regex=true the replacement may use \1 or $1 capture groups. If the fragment is missing, the file stays as it was.</source>
      <translation>Заменяет текст в одном файле проекта: точный фрагмент или регулярное выражение при regex=true. Если фрагмент встречается больше одного раза, файл не меняется, пока не включена замена всех вхождений. Пустая новая строка удаляет фрагмент. При regex=true в замене можно использовать группы \1 или $1. Если фрагмента нет, файл остаётся как был.</translation>
    </message>
    <message>
      <source>Delete file</source>
      <translation>Удаление файла</translation>
    </message>
    <message>
      <source>Deletes a file. Does not delete a directory. A path outside the project needs confirmation.</source>
      <translation>Удаляет файл. Каталог не удаляет. Путь вне проекта требует подтверждения.</translation>
    </message>
    <message>
      <source>Rename file</source>
      <translation>Переименование файла</translation>
    </message>
    <message>
      <source>Renames or moves a file. Does not overwrite an existing file. Does not rename directories.</source>
      <translation>Переименовывает или перемещает файл. Существующий файл не перезаписывает. Каталоги не переименовывает.</translation>
    </message>
    <message>
      <source>PDF text</source>
      <translation>Текст PDF</translation>
    </message>
    <message>
      <source>Extracts text from a PDF in the project or from an http(s) address. Decodes Flate and LZW compression. A slice can be taken: from which character and how many. A download by address asks permission the same way as a web search.</source>
      <translation>Достаёт текст из PDF в проекте или по адресу http(s). Понимает сжатие Flate и LZW. Можно взять кусок: с какого символа и сколько. Скачивание по адресу спрашивает разрешение так же, как поиск в сети.</translation>
    </message>
    <message>
      <source>PDF page image</source>
      <translation>Картинка страницы PDF</translation>
    </message>
    <message>
      <source>Renders PDF pages to PNG at 36 to 300 dots per inch. Pages are set by number, by range 1-3 or by list 1,4; at most 12 at a time. The files go to the given folder or to ___project___/tmp, and they can be shown in chat as a picture.</source>
      <translation>Рисует страницы PDF в PNG с разрешением от 36 до 300 точек на дюйм. Страницы задаются номером, диапазоном 1-3 или списком 1,4; за раз не больше 12. Файлы попадают в указанную папку или в ___project___/tmp, и их можно показать в чате картинкой.</translation>
    </message>
    <message>
      <source>Command</source>
      <translation>Команда</translation>
    </message>
    <message>
      <source>Runs shell commands in a real terminal window: the command is typed into a shell on a pseudo terminal, the output is read and the window is closed when the command ends. Several independent commands can be passed in one call. The user confirms a program and paths outside the project. The filter argument keeps only matching output lines before file:line extraction and before truncation: words are fixed words (case-insensitive), regex is a regular expression. Without filter the reply is unchanged. If the program waits for an input line, the last lines are shown to the user and the answer is written to its stdin. For window programs and servers the background mode is used.</source>
      <translation>Запускает команды оболочки в настоящем окне терминала: команда вводится в оболочку на псевдоконсоли, вывод читается, а окно закрывается, когда команда завершилась. Несколько независимых команд можно передать за один вызов. Программу и пути вне проекта подтверждает пользователь. Аргумент filter оставляет только подходящие строки вывода до извлечения file:line и до обрезки: words — фиксированные слова (без учёта регистра), regex — регулярное выражение. Без filter ответ прежний. Если программа ждёт строку ввода, последние строки показываются пользователю, и его ответ уходит ей на вход. Для оконных программ и серверов включается фоновый режим.</translation>
    </message>
    <message>
      <source>Terminal: type text</source>
      <translation>Терминал: ввод текста</translation>
    </message>
    <message>
      <source>Types text into the interactive terminal window: a real shell on a pseudo terminal. Enter is sent unless the call says otherwise. The window is created hidden when it does not exist yet, and the user opens it from the terminal list. Use it for programs that ask questions: ssh, password prompts, editors, installers.</source>
      <translation>Вводит текст в интерактивное окно терминала: настоящая оболочка на псевдоконсоли. Enter посылается, если в вызове не сказано иное. Если окна ещё нет, оно создаётся скрытым, а пользователь открывает его из списка терминалов. Нужно для программ, которые что-то спрашивают: ssh, запрос пароля, редакторы, установщики.</translation>
    </message>
    <message>
      <source>Terminal: read screen</source>
      <translation>Терминал: чтение экрана</translation>
    </message>
    <message>
      <source>Returns the last rows of the interactive terminal screen (1 to 200, default 40). Read it after terminal_write to see a prompt, a password question or the output of an interactive program. The command window of run_command is a different window.</source>
      <translation>Возвращает последние строки экрана интерактивного терминала (от 1 до 200, по умолчанию 40). Читайте после terminal_write, чтобы увидеть приглашение, запрос пароля или вывод интерактивной программы. Окно вывода run_command — это другое окно.</translation>
    </message>
    <message>
      <source>Ask permission</source>
      <translation>Запрос разрешения</translation>
    </message>
    <message>
      <source>Asks the user for permission before an action: a web search when the tool does not run it itself, and also deletion, renaming, overwriting and other destructive file changes. The answer is approved or rejected. The Always option remembers the program.</source>
      <translation>Спрашивает у пользователя разрешение до действия: поиск в сети, если его выполняет не сам инструмент, а также удаление, переименование, перезапись и другие опасные изменения файлов. Ответ — разрешено или отклонено. Вариант «Всегда» запоминает программу.</translation>
    </message>
    <message>
      <source>Web</source>
      <translation>Веб</translation>
    </message>
    <message>
      <source>Web search</source>
      <translation>Поиск в сети</translation>
    </message>
    <message>
      <source>Searches the internet and returns titles, addresses and short snippets. A snippet without a number, date or fact does not replace the page: the page is read in a separate call. The engine is set by the call: DuckDuckGo, Bing, Google or Yandex. Results from 1 to 30. The first call is confirmed by the user. If the result list was not parsed, that does not mean the web is empty.</source>
      <translation>Ищет в интернете и возвращает заголовки, адреса и короткие выдержки. Выдержка без числа, даты или факта страницу не заменяет: её читают отдельным вызовом. Поисковик задаётся вызовом: DuckDuckGo, Bing, Google или Яндекс. Результатов от 1 до 30. Первый вызов подтверждает пользователь. Если выдача не разобрана, это не значит, что в сети пусто.</translation>
    </message>
    <message>
      <source>Read page text</source>
      <translation>Текст страницы</translation>
    </message>
    <message>
      <source>Reads http(s) pages as text. One address goes to url, up to 30 addresses go to urls in one call. The addresses come from search results, not the search result page itself. The first call is confirmed by the user, and the Always option then covers the search, this reading and PDF downloads. You can set from which character each page is read and how much. The batch shares the total text volume, so with many addresses each page is shorter. A title and a short excerpt are not a fact.</source>
      <translation>Читает страницы http(s) как текст. Один адрес передаётся в url, до 30 адресов — в urls одним вызовом. Адреса берут из выдачи поиска, а не саму страницу выдачи. Первый вызов подтверждает пользователь, и вариант «Всегда» затем покрывает поиск, это чтение и скачивание PDF. Можно указать, с какого символа читать каждую страницу и сколько. Пакет делит общий объём текста, поэтому при многих адресах каждая страница короче. Заголовок и короткий отрывок фактом не являются.</translation>
    </message>
    <message>
      <source>Work plan</source>
      <translation>План работы</translation>
    </message>
    <message>
      <source>Records the plan of the current task, then the plan is carried out. For each part it is stated whether to do it itself, hand it to a child worker or make a repeating step a tool. If this call is not in the specialization, the plan step is skipped.</source>
      <translation>Записывает план текущей задачи, после чего план выполняется. Для каждой части указывается, делать её самому, отдать дочернему воркеру или оформить повторяющийся шаг инструментом. Если этого вызова нет в специализации, шаг плана пропускается.</translation>
    </message>
    <message>
      <source>Delegate task</source>
      <translation>Делегирование</translation>
    </message>
    <message>
      <source>Creates a child worker for a part that is cheaper as its own chat: a large independent piece, a lack of context, another modality (image, speech, audio, video). A short lookup stays here. An already finished child can be called again.</source>
      <translation>Создаёт дочернего воркера для части, которую дешевле вести отдельным чатом: большой независимый кусок, нехватка контекста, другая модальность (картинка, речь, звук, видео). Короткий поиск остаётся здесь. Уже завершённого дочернего можно вызвать снова.</translation>
    </message>
    <message>
      <source>Child workers</source>
      <translation>Дочерние воркеры</translation>
    </message>
    <message>
      <source>A list of direct child workers: identifier, type, state and task. The identifier is needed to continue the same worker, including one that has already finished.</source>
      <translation>Список прямых дочерних воркеров: идентификатор, тип, состояние и задача. Идентификатор нужен, чтобы продолжить того же воркера, в том числе уже завершившего работу.</translation>
    </message>
    <message>
      <source>Child result</source>
      <translation>Результат дочернего</translation>
    </message>
    <message>
      <source>The full report of one direct child worker. A short report also arrives by itself but may be clipped; this call reads it in full.</source>
      <translation>Полный отчёт одного прямого дочернего воркера. Краткий отчёт приходит и сам, но может быть обрезан; этот вызов читает его целиком.</translation>
    </message>
    <message>
      <source>Dismiss child worker</source>
      <translation>Закрытие дочернего</translation>
    </message>
    <message>
      <source>Removes a finished or temporary direct child worker together with its descendants. A worker with a still running assignment is not dismissed.</source>
      <translation>Убирает завершённого или временного прямого дочернего воркера вместе с его потомками. Воркер с ещё идущим заданием не закрывается.</translation>
    </message>
    <message>
      <source>Create tool</source>
      <translation>Создать инструмент</translation>
    </message>
    <message>
      <source>Creates a shared tool for a narrow job that will repeat: fetch, parse, build, lint, convert, batch edit. A one-off step is not made a tool. A created tool can be deleted with the delete_tool function.</source>
      <translation>Создаёт общий инструмент для узкой работы, которая будет повторяться: скачать, разобрать, собрать, проверить, преобразовать, массово поправить. Одноразовый шаг так не оформляется. Удалить созданный инструмент можно функцией delete_tool.</translation>
    </message>
    <message>
      <source>Delete tool</source>
      <translation>Удалить инструмент</translation>
    </message>
    <message>
      <source>Deletes a shared tool by tool_id or by its exact name. A busy tool cannot be deleted — its current run must finish first. Deletes tools only, not workers.</source>
      <translation>Удаляет общий инструмент по tool_id или точному имени. Занятый инструмент удалить нельзя — сначала должен завершиться его текущий запуск. Удаляет только инструменты, не воркеров.</translation>
    </message>
    <message>
      <source>Run tool</source>
      <translation>Запуск инструмента</translation>
    </message>
    <message>
      <source>Runs a shared tool and waits for its report. One worker calls it at a time, the others wait in a queue. A text tool receives the task in plain language. An image, audio, video, speech or embedding tool receives one JSON object with its parameters, not a chat instruction.</source>
      <translation>Запускает общий инструмент и ждёт его отчёт. Одновременно его вызывает один воркер, остальные ждут в очереди. Текстовому инструменту передаётся задача словами. Инструменту картинки, звука, видео, речи или эмбеддингов передаётся один объект JSON с его параметрами, а не инструкция чата.</translation>
    </message>
    <message>
      <source>Complete task</source>
      <translation>Завершение задачи</translation>
    </message>
    <message>
      <source>A child worker tells the parent that its part is done. The root worker does not have this call: it answers the user with a chat message.</source>
      <translation>Дочерний воркер сообщает родителю, что его часть сделана. У корневого воркера этого вызова нет: пользователю он отвечает сообщением в чате.</translation>
    </message>
    <message>
      <source>Finish task with report</source>
      <translation>Завершить задачу с отчётом</translation>
    </message>
    <message>
      <source>The task counts as finished only with this call, and the report is required: the full report text for the user goes into the report argument. The report is delivered once — by this call; do not repeat it as separate reply text. A call without a report is rejected and the task stays unfinished.</source>
      <translation>Задача считается завершённой только этим вызовом, и отчёт обязателен: полный текст отчёта для пользователя передаётся в аргументе report. Отчёт доставляется один раз — этим вызовом; не дублируй его отдельным текстом ответа. Вызов без отчёта отклоняется, задача остаётся незавершённой.</translation>
    </message>
    <message>
      <source>Add group member</source>
      <translation>Добавить в группу</translation>
    </message>
    <message>
      <source>Adds an interlocutor to the discussion group and creates the group if it does not exist yet. Each member must have its own model profile. Members speak in turn and do not create child workers.</source>
      <translation>Добавляет собеседника в группу обсуждения и создаёт группу, если её ещё нет. У каждого участника должен быть свой профиль модели. Участники говорят по очереди и не создают дочерних воркеров.</translation>
    </message>
    <message>
      <source>Group members</source>
      <translation>Участники группы</translation>
    </message>
    <message>
      <source>The list of the members of your group: name, type, role, identifier and state.</source>
      <translation>Список участников своей группы: имя, тип, роль, идентификатор и состояние.</translation>
    </message>
    <message>
      <source>Speak in group</source>
      <translation>Реплика в группе</translation>
    </message>
    <message>
      <source>The narrator answers with facts from the project or from a page opened after a search. A title and a short excerpt do not count as a fact. Do not repeat yourself.</source>
      <translation>Ведущий отвечает фактами из проекта или со страницы, открытой после поиска. Заголовок и короткий отрывок фактом не считаются. Не повторяй себя.</translation>
    </message>
    <message>
      <source>Await the group</source>
      <translation>Ожидание группы</translation>
    </message>
    <message>
      <source>A member who does not need to speak or vote right now waits for its turn. This does not stop the others. The narrator and the one who must vote do not park with this call.</source>
      <translation>Участник, которому сейчас не нужно говорить или голосовать, ждёт своего хода. Остальных это не останавливает. Ведущий и тот, кто должен голосовать, этим вызовом не паркуются.</translation>
    </message>
    <message>
      <source>End turn</source>
      <translation>Конец хода</translation>
    </message>
    <message>
      <source>Passes the floor to the other side. The discussion continues until agreement. After a unanimous vote no new round is opened.</source>
      <translation>Передаёт ход другой стороне. Обсуждение продолжается до согласия. После единогласного голосования новый круг не открывается.</translation>
    </message>
    <message>
      <source>Propose to group</source>
      <translation>Предложение группе</translation>
    </message>
    <message>
      <source>The chief puts the shared answer to a vote when agreement already exists. A rejection continues the discussion. After a unanimous decision no new round is opened.</source>
      <translation>Главный ставит общий ответ на голосование, когда согласие уже есть. Отказ продолжает обсуждение. После единогласного решения новый круг не открывается.</translation>
    </message>
    <message>
      <source>Vote in group</source>
      <translation>Голос в группе</translation>
    </message>
    <message>
      <source>A vote on the current proposal. Everyone approving ends the discussion. A rejection returns the floor to the debate until there is agreement.</source>
      <translation>Голос по текущему предложению. Согласие всех завершает обсуждение. Отказ возвращает ход к спору, пока не будет согласия.</translation>
    </message>
    <message>
      <source>Ask the user</source>
      <translation>Вопрос пользователю</translation>
    </message>
    <message>
      <source>Asks the user one question and waits for the answer. Several unknowns are listed in that same question. An empty answer or a cancel means the detail is still unknown: that part is not filled in with a guess.</source>
      <translation>Задаёт пользователю один вопрос и ждёт ответ. Несколько неизвестных перечисляются в этом же вопросе. Пустой ответ или отмена значит, что деталь всё ещё неизвестна: эту часть не заполняют догадкой.</translation>
    </message>
    <message>
      <source>Read settings</source>
      <translation>Чтение настроек</translation>
    </message>
    <message>
      <source>Reads the program or project settings: worker limits, action control flags, always allowed commands, model profiles, presets and MCP servers. The API key is not shown, only the fact that it is set. MCP servers (a user may write NCP) are program tool servers, not model profiles. Every read is confirmed by the user.</source>
      <translation>Читает настройки программы или проекта: лимиты воркеров, флаги контроля действий, всегда разрешённые команды, профили моделей, пресеты и серверы MCP. Ключ API не показывается, только факт, что он задан. Серверы MCP (их могут назвать NCP) — это серверы инструментов программы, не профили моделей. Каждое чтение подтверждает пользователь.</translation>
    </message>
    <message>
      <source>Edit settings</source>
      <translation>Правка настроек</translation>
    </message>
    <message>
      <source>Changes the program or project settings when a profile or a setting does not fit the task. The settings are read first. The user sees every field as an old value and a new value and confirms the write. The API key cannot be read or written. MCP servers are edited only in the program settings: they are not invented and ports are not scanned.</source>
      <translation>Меняет настройки программы или проекта, если профиль или параметр не подходит задаче. Сначала настройки читаются. Пользователь видит каждое поле как старое значение и новое и подтверждает запись. Ключ API прочитать и записать нельзя. Серверы MCP правятся только в настройках программы: их не выдумывают и порты не сканируют.</translation>
    </message>
    <message>
      <source>Propose decision</source>
      <translation>Предложение решения</translation>
    </message>
    <message>
      <source>Records a structured decision: which options were considered, which one was chosen, why and with what confidence. The result is saved in the project. The call exists only for a worker of the Decisions class; a checkbox on an ordinary text worker does not add it.</source>
      <translation>Записывает структурированное решение: какие варианты рассмотрены, какой выбран, почему и с какой уверенностью. Результат сохраняется в проекте. Вызов есть только у воркера класса Decisions; галочка на обычном текстовом воркере его не добавляет.</translation>
    </message>
  </context>
  <context>
    <name>UserInterface</name>
    <message>
      <source>Running commands</source>
      <translation>Выполняющиеся команды</translation>
    </message>
    <message>
      <source>Terminal — %1</source>
      <translation>Терминал — %1</translation>
    </message>
    <message>
      <source>to parent</source>
      <translation>родителю</translation>
    </message>
    <message>
      <source>to parent «%1»</source>
      <translation>родителю «%1»</translation>
    </message>
    <message>
      <source>Worker</source>
      <translation>Воркер</translation>
    </message>
    <message>
      <source>
[shell finished]
</source>
      <translation>
[оболочка завершена]
</translation>
    </message>
  </context>
  <context>
    <name>SettingsTools</name>
    <message>
      <source>worker tree depth</source>
      <translation>глубина дерева воркеров</translation>
    </message>
    <message>
      <source>concurrent workers</source>
      <translation>одновременные воркеры</translation>
    </message>
    <message>
      <source>model request timeout, s</source>
      <translation>таймаут запроса к модели, с</translation>
    </message>
    <message>
      <source>confirm shell commands</source>
      <translation>подтверждать команды оболочки</translation>
    </message>
    <message>
      <source>confirm files outside the project</source>
      <translation>подтверждать файлы вне проекта</translation>
    </message>
    <message>
      <source>confirm system settings</source>
      <translation>подтверждать системные настройки</translation>
    </message>
  </context>
  <context>
    <name>LicenseDialog</name>
    <message>
      <location filename="../src/licensedialog.cpp" line="21" />
      <source>License</source>
      <translation>Лицензия</translation>
    </message>
    <message>
      <location filename="../src/licensedialog.cpp" line="41" />
      <source>The license text could not be loaded.</source>
      <translation>Текст лицензии не удалось загрузить.</translation>
    </message>
    <message>
      <location filename="../src/licensedialog.cpp" line="45" />
      <source>Copy</source>
      <translation>Копировать</translation>
    </message>
    <message>
      <location filename="../src/licensedialog.cpp" line="46" />
      <source>Close</source>
      <translation>Закрыть</translation>
    </message>
  </context>
<context>
    <name>DebugWindow</name>
    <message>
        <source>Debug window</source>
        <translation>Отладочное окно</translation>
    </message>
    <message>
        <source>Show forwarded context between workers</source>
        <translation>Показывать пересылаемый контекст между воркерами</translation>
    </message>
    <message>
        <source>Worker</source>
        <translation>Воркер</translation>
    </message>
    <message>
        <source>Show prefix</source>
        <translation>Показать префикс</translation>
    </message>
    <message>
        <source>Worker prefix</source>
        <translation>Префикс воркера</translation>
    </message>
    <message>
        <source>System prompt</source>
        <translation>Системный промпт</translation>
    </message>
    <message>
        <source>The agent has no system prompt yet.</source>
        <translation>У агента пока нет системного промпта.</translation>
    </message>
    <message>
        <source>The agent is not created yet; the system prompt is not available.</source>
        <translation>Агент ещё не создан; системный промпт недоступен.</translation>
    </message>
    <message>
        <source>The worker prefix is empty.</source>
        <translation>Префикс воркера пуст.</translation>
    </message>
    <message>
        <source>Confirm continuation of work</source>
        <translation>Подтверждать продолжение работы</translation>
    </message>
    <message>
        <source>Child worker answer</source>
        <translation>Ответ дочернего воркера</translation>
    </message>
    <message>
        <source>Forwarded context between workers</source>
        <translation>Пересылаемый контекст между воркерами</translation>
    </message>
    <message>
        <source>Continue</source>
        <translation>Продолжить</translation>
    </message>
    <message>
        <source>Worker task</source>
        <translation>Задача воркера</translation>
    </message>
    <message>
        <source>The worker task is empty.</source>
        <translation>Задача воркера пуста.</translation>
    </message>
    <message>
        <source>View worker requests</source>
        <translation>Просмотр запросов воркеров</translation>
    </message>
    <message>
        <source>View worker responses</source>
        <translation>Просмотр ответов воркеров</translation>
    </message>
    <message>
        <source>View autocomplete requests</source>
        <translation>Просмотр запросов автодополнения</translation>
    </message>
    <message>
        <source>View autocomplete responses</source>
        <translation>Просмотр ответов автодополнения</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>Очистить</translation>
    </message>
</context>
  <context>
    <name>HelpWindow</name>
    <message>
        <source>Help</source>
        <translation>Справка</translation>
    </message>
    <message>
        <source>Contents</source>
        <translation>Содержание</translation>
    </message>
    <message>
        <source>Search</source>
        <translation>Поиск</translation>
    </message>
    <message>
        <source>Back</source>
        <translation>Назад</translation>
    </message>
    <message>
        <source>Forward</source>
        <translation>Вперёд</translation>
    </message>
    <message>
        <source>Page not found</source>
        <translation>Страница не найдена</translation>
    </message>
    <message>
        <source>Nothing found</source>
        <translation>Ничего не найдено</translation>
    </message>
    <message>
        <source>User guide</source>
        <translation>Руководство пользователя</translation>
    </message>
    <message>
        <source>No such target: %1</source>
        <translation>Неизвестная цель перехода: %1</translation>
    </message>
    <message>
        <source>The settings section is not known: %1</source>
        <translation>Неизвестный раздел настроек: %1</translation>
    </message>
    <message>
        <source>No project is open: open a project first.</source>
        <translation>Проект не открыт: сначала откройте проект.</translation>
    </message>
    <message>
        <source>The project tree panel could not be shown: check the window layout.</source>
        <translation>Панель дерева проекта не удалось показать: проверьте расположение панелей окна.</translation>
    </message>
    <message>
        <source>The target window could not be brought to the front: %1</source>
        <translation>Не удалось вывести нужное окно на передний план: %1</translation>
    </message>
    <message>
        <source>Unknown menu: %1</source>
        <translation>Неизвестное меню: %1</translation>
    </message>
    <message>
        <source>Unknown menu item: %1</source>
        <translation>Неизвестный пункт меню: %1</translation>
    </message>
    <message>
        <source>No help pages were found.</source>
        <translation>Страницы справки не найдены.</translation>
    </message>
    <message>
        <source>The help is read from the directory next to the program. Check that these paths exist:</source>
        <translation>Справка читается из каталога рядом с программой. Проверьте, что эти пути существуют:</translation>
    </message>
    <message>
        <source>Expected directory: %1</source>
        <translation>Ожидался каталог: %1</translation>
    </message>
    <message>
        <source>Expected index file: %1</source>
        <translation>Ожидался файл индекса: %1</translation>
    </message>
  </context>
  <context>
    <name>DockTitleBar</name>
    <message>
        <source>Open help for this panel</source>
        <translation>Открыть справку по этой панели</translation>
    </message>
    <message>
        <source>Other panels</source>
        <translation>Другие панели</translation>
    </message>
  </context>
  <context>
    <name>Hotkeys</name>
    <message>
      <source>New directory</source>
      <translation>Новая директория</translation>
    </message>
    <message>
      <source>Existing directory</source>
      <translation>Существующая директория</translation>
    </message>
    <message>
      <source>Open…</source>
      <translation>Открыть…</translation>
    </message>
    <message>
      <source>Open last project</source>
      <translation>Открыть последний проект</translation>
    </message>
    <message>
      <source>Clear all</source>
      <translation>Очистить всё</translation>
    </message>
    <message>
      <source>Balance…</source>
      <translation>Баланс…</translation>
    </message>
    <message>
      <source>Settings</source>
      <translation>Настройки</translation>
    </message>
    <message>
      <source>Exit</source>
      <translation>Выход</translation>
    </message>
    <message>
      <source>Main chat</source>
      <translation>Главный чат</translation>
    </message>
    <message>
      <source>Team</source>
      <translation>Команда</translation>
    </message>
    <message>
      <source>Journal</source>
      <translation>Журнал</translation>
    </message>
    <message>
      <source>Terminal</source>
      <translation>Терминал</translation>
    </message>
    <message>
      <source>Previous confirmation</source>
      <translation>Предыдущее подтверждение</translation>
    </message>
    <message>
      <source>Next confirmation</source>
      <translation>Следующее подтверждение</translation>
    </message>
    <message>
      <source>Project tree</source>
      <translation>Дерево проекта</translation>
    </message>
    <message>
      <source>Compress context</source>
      <translation>Сжать контекст</translation>
    </message>
    <message>
      <source>Abort</source>
      <translation>Прервать</translation>
    </message>
    <message>
      <source>Report to parent</source>
      <translation>Отчёт родителю</translation>
    </message>
    <message>
      <source>Create diagram</source>
      <translation>Создать схему</translation>
    </message>
    <message>
      <source>My diagram</source>
      <translation>Моя схема</translation>
    </message>
    <message>
      <source>Project settings…</source>
      <translation>Настройки проекта…</translation>
    </message>
    <message>
      <source>Commit…</source>
      <translation>Зафиксировать…</translation>
    </message>
    <message>
      <source>Push</source>
      <translation>Отправить</translation>
    </message>
    <message>
      <source>Pull</source>
      <translation>Получить</translation>
    </message>
    <message>
      <source>Create branch…</source>
      <translation>Создать ветку…</translation>
    </message>
    <message>
      <source>Switch branch…</source>
      <translation>Переключить ветку…</translation>
    </message>
    <message>
      <source>Add</source>
      <translation>Добавить</translation>
    </message>
    <message>
      <source>User guide</source>
      <translation>Руководство пользователя</translation>
    </message>
    <message>
      <source>Statistics</source>
      <translation>Статистика</translation>
    </message>
    <message>
      <source>Check for updates</source>
      <translation>Проверить обновления</translation>
    </message>
    <message>
      <source>License…</source>
      <translation>Лицензия…</translation>
    </message>
    <message>
      <source>About…</source>
      <translation>О программе…</translation>
    </message>
    <message>
      <source>File</source>
      <translation>Файл</translation>
    </message>
    <message>
      <source>Window</source>
      <translation>Окно</translation>
    </message>
    <message>
      <source>Worker</source>
      <translation>Воркер</translation>
    </message>
    <message>
      <source>Project</source>
      <translation>Проект</translation>
    </message>
    <message>
      <source>Version control</source>
      <translation>Контроль версий</translation>
    </message>
    <message>
      <source>Help</source>
      <translation>Справка</translation>
    </message>
    <message>
      <source>New blitz project</source>
      <translation>Новый блиц-проект</translation>
    </message>
    <message>
      <source>Close project</source>
      <translation>Закрыть проект</translation>
    </message>
    <message>
      <source>Blitz list</source>
      <translation>Блиц-лист</translation>
    </message>
  </context>
  <context>
    <name>LocalServer</name>
    <message>
      <source>Not enough video memory to start the local model %1 on the GPU: it needs about %2 MB and only %3 MB are available. Choose Auto or Processor only in Settings - Local models.</source>
      <translation>Недостаточно видеопамяти для запуска локальной модели %1 на GPU: нужно около %2 МБ, а доступно только %3 МБ. Выберите «Авто» или «Только процессор» в Настройки - Локальные модели.</translation>
    </message>
    <message>
      <source>The local model %1 did not start on the GPU (%2): it is started on the CPU.</source>
      <translation>Локальная модель %1 не запустилась на GPU (%2): она запущена на процессоре.</translation>
    </message>
    <message>
      <source>The GPU build of llama.cpp is not installed (%1): the local model %2 is started on the CPU. Run %3 to add it.</source>
      <translation>GPU-сборка llama.cpp не установлена (%1): локальная модель %2 запущена на процессоре. Запустите %3, чтобы её добавить.</translation>
    </message>
    <message>
      <source>No video card usable by the Vulkan build of llama.cpp was found: the local model %1 is started on the CPU.</source>
      <translation>Видеокарта, пригодная для Vulkan-сборки llama.cpp, не найдена: локальная модель %1 запущена на процессоре.</translation>
    </message>
    <message>
      <source>Not enough video memory for the local model %1 (%2 MB needed, %3 MB available): it is started on the CPU.</source>
      <translation>Недостаточно видеопамяти для локальной модели %1 (нужно %2 МБ, доступно %3 МБ): она запущена на процессоре.</translation>
    </message>
    <message>
      <source>The llama.cpp server is missing: %1. Run %2 to download it.</source>
      <translation>Сервер llama.cpp не найден: %1. Запустите %2, чтобы скачать его.</translation>
    </message>
    <message>
      <source>Not enough free memory to start the local model %1: it needs about %2 MB (%3 MB for the model plus %4 MB of reserve) and only %5 MB are free. Close other programs or stop another local model and try again.</source>
      <translation>Недостаточно свободной памяти для запуска локальной модели %1: нужно около %2 МБ (%3 МБ для модели плюс %4 МБ запаса), а свободно только %5 МБ. Закройте другие программы или остановите другую локальную модель и повторите попытку.</translation>
    </message>
    <message>
      <source>Unknown local model: %1</source>
      <translation>Неизвестная локальная модель: %1</translation>
    </message>
    <message>
      <source>Cannot start the local server %1: %2</source>
      <translation>Не удалось запустить локальный сервер %1: %2</translation>
    </message>
    <message>
      <source>The local server of %1 did not answer on port %2 within %3 seconds.</source>
      <translation>Локальный сервер модели %1 не ответил на порту %2 за %3 с.</translation>
    </message>
    <message>
      <source>The process has ended: %1</source>
      <translation>Процесс завершился: %1</translation>
    </message>
    <message>
      <source>See the log %1.</source>
      <translation>Смотрите журнал %1.</translation>
    </message>
    <message>
      <source>The local model %1 is still loading.</source>
      <translation>Локальная модель %1 всё ещё загружается.</translation>
    </message>
    <message>
      <source>Port %1 of the local model %2 is taken by another program. Free the port or change it in config/models.ini.</source>
      <translation>Порт %1 локальной модели %2 занят другой программой. Освободите порт или измените его в config/models.ini.</translation>
    </message>
    <message>
      <source>The local model %1 is not downloaded. Download it in Settings - Local models.</source>
      <translation>Локальная модель %1 не скачана. Скачайте её в Настройки - Локальные модели.</translation>
    </message>
    <message>
      <source>Port %1 of the local model %2 is taken by another program.</source>
      <translation>Порт %1 локальной модели %2 занят другой программой.</translation>
    </message>
    <message>
      <source>The local model %1 is not downloaded.</source>
      <translation>Локальная модель %1 не скачана.</translation>
    </message>
    <message>
      <source>The llama.cpp server is missing: %1.</source>
      <translation>Сервер llama.cpp не найден: %1.</translation>
    </message>
    <message>
      <source>The local model %1 is starting.</source>
      <translation>Локальная модель %1 запускается.</translation>
    </message>
  </context>
  <context>
    <name>QWidgetTextControl</name>
    <message>
      <source>&amp;Copy</source>
      <translation>&amp;Копировать</translation>
    </message>
    <message>
      <source>&amp;Paste</source>
      <translation>&amp;Вставить</translation>
    </message>
  </context>
</TS>