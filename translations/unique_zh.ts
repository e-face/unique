<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS []>
<TS version="2.1" language="zh_CN">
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
      <translation>未设置语言模型客户端。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="916" />
      <source>The function call limit has been reset (%1). Continuing.</source>
      <translation>函数调用限额已重置（%1）。继续工作。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="922" />
      <source>The function call budget is exhausted (%1). Finishing.</source>
      <translation>函数调用预算已用尽（%1）。结束工作。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="939" />
      <source>The dialog with the model was forcibly interrupted: the function call limit was exhausted (%1), the user chose to finish. The task was not completed by the model.</source>
      <translation>与模型的对话被强制中断：函数调用次数上限已用尽（%1），用户选择了结束。模型未能完成任务。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1210" />
      <location filename="../src/agent.cpp" line="1240" />
      <location filename="../src/agent.cpp" line="1297" />
      <location filename="../src/agent.cpp" line="1356" />
      <source>The agent is busy with a previous request.</source>
      <translation>智能体正忙（上一个请求）。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1344" />
      <source>New task from the parent: collapsing previous work into a summary…</source>
      <translation>来自父级的新任务：正在将先前工作汇总…</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1386" />
      <source>stopped by the user</source>
      <translation>已被用户停止</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1393" />
      <source>The dialog with the model was forcibly interrupted: %1. The task was not completed by the model.</source>
      <translation>与模型的对话被强制中断：%1。模型未能完成任务。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1395" />
      <source>The dialog with the model was interrupted: %1.
Continue working or finish the task?</source>
      <translation>与模型的对话已中断：%1。
继续工作还是结束任务？</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1474" />
      <source>Model response</source>
      <translation>模型回复</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1490" />
      <source>the model returned an empty summary</source>
      <translation>模型返回空摘要</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1556" />
      <source>Fixing the function call history and retrying the request.</source>
      <translation>正在修正函数调用历史并重试。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1567" />
      <source>The context window is full. Compacting the history and retrying the request without losing the gist of the conversation.</source>
      <translation>上下文窗口已满。正在压缩历史并重试请求，同时保留对话要点。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1723" />
      <source>Nothing to compact: the history fits in the context window.</source>
      <translation>无需压缩：历史已适合上下文窗口。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1741" />
      <source>Compacting the previous part of the conversation with the model (%1 chunks)…</source>
      <translation>正在用模型压缩先前对话（%1 段）…</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1745" />
      <source>Compacting the previous part of the conversation with the model…</source>
      <translation>正在用模型压缩先前对话…</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1755" />
      <source>the model client is not set</source>
      <translation>未设置模型客户端</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1776" />
      <source>Summary request</source>
      <translation>摘要请求</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1803" />
      <source>Failed to compact the history through the model (%1); kept a text excerpt instead.</source>
      <translation>无法通过模型压缩历史（%1）；已保留文本摘要。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="1832" />
      <source>Context compacted: the model receives the task statement, a summary of the previous work and the last messages.</source>
      <translation>上下文已压缩：模型收到任务表述、此前工作的摘要以及最近的消息。</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="2167" />
      <source>Request</source>
      <translation>请求</translation>
    </message>
    <message>
      <location filename="../src/agent.cpp" line="2450" />
      <source>The function call limit is exhausted (%1). Waiting for a decision.</source>
      <translation>函数调用限额已用尽（%1）。等待决定。</translation>
    </message>
    <message>
      <source>the model returned an empty reply</source>
      <translation>模型返回了空回复</translation>
    </message>
    <message>
      <source>the model stopped without calling finish_task/complete_task</source>
      <translation>模型已停止，未调用 finish_task/complete_task</translation>
    </message>
    <message>
      <source>The request cycle is ending without a finish_task/complete_task call, so the task is not reported as finished.
Reason: %1</source>
      <translation>请求循环即将结束，但未调用 finish_task/complete_task，因此任务不会被报告为已完成。
原因：%1</translation>
    </message>
  </context>
  <context>
    <name>AppSettings</name>
    <message>
      <location filename="../src/appsettings.cpp" line="3164" />
      <source>No model profile selected.</source>
      <translation>未选择模型配置。</translation>
    </message>
    <message>
      <location filename="../src/appsettings.cpp" line="3204" />
      <source>Preset not found.</source>
      <translation>未找到预设。</translation>
    </message>
    <message>
      <location filename="../src/appsettings.cpp" line="2360" />
      <source>Tool call statistics</source>
      <translation>工具调用统计</translation>
    </message>
    <message>
      <location filename="../src/appsettings.cpp" line="2362" />
      <source>Total calls: %1</source>
      <translation>总调用次数：%1</translation>
    </message>
  </context>
  <context>
    <name>BalanceDialog</name>
    <message>
      <location filename="../src/balancedialog.cpp" line="29" />
      <source>Balance</source>
      <translation>余额</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="34" />
      <source>Profile</source>
      <translation>配置</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="34" />
      <source>Balance / status</source>
      <translation>余额 / 状态</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="43" />
      <source>Refresh</source>
      <translation>刷新</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="48" />
      <source>Close</source>
      <translation>关闭</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="54" />
      <source>Balance by model profiles:</source>
      <translation>按模型配置的余额：</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="215" />
      <source>HTML response (needs the balance API, not the dashboard page). For DashScope/Qwen: /api/v1/quotas</source>
      <translation>返回了 HTML（需要余额 API，而不是账户页面）。DashScope/Qwen 用：/api/v1/quotas</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="221" />
      <source>response is not JSON: %1 (%2)</source>
      <translation>响应不是 JSON：%1（%2）</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="255" />
      <source>no value in JSON at path «%1»</source>
      <translation>JSON 中路径“%1”没有值</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="328" />
      <source>could not recognize the balance in the API response (set the balance JSON path in the profile)</source>
      <translation>无法从 API 响应中识别余额（请在配置中设置余额 JSON 路径）</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="353" />
      <source>(no profiles)</source>
      <translation>（无配置）</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="354" />
      <source>Add a profile in the settings</source>
      <translation>请在设置中添加配置</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="365" />
      <source>—</source>
      <translation>—</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="419" />
      <source>balance URL is not set in the profile</source>
      <translation>配置中未设置余额 URL</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="426" />
      <source>API token is not set</source>
      <translation>未设置 API 令牌</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="434" />
      <source>API address (base URL) is not set</source>
      <translation>未设置 API 地址 (base URL)</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="442" />
      <source>could not build the request URL</source>
      <translation>无法构建请求 URL</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="446" />
      <source>requesting…</source>
      <translation>请求中…</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="472" />
      <source>network error: %1</source>
      <translation>网络错误：%1</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="482" />
      <source>HTTP %1</source>
      <translation>HTTP %1</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="486" />
      <source>HTTP %1: %2</source>
      <translation>HTTP %1：%2</translation>
    </message>
    <message>
      <location filename="../src/balancedialog.cpp" line="497" />
      <source>balance not found in the response</source>
      <translation>响应中未找到余额</translation>
    </message>
  </context>
  <context>
    <name>ChatMessageFrame</name>
    <message>
      <location filename="../src/conversationwidget.cpp" line="445" />
      <location filename="../src/conversationwidget.cpp" line="479" />
      <source>Collapse / expand</source>
      <translation>折叠 / 展开</translation>
    </message>
  </context>
  <context>
    <name>ChatSession</name>
    <message>
      <location filename="../src/chatsession.cpp" line="103" />
      <source>Work stopped: the function call limit is exhausted.</source>
      <translation>工作已停止：函数调用次数上限已用尽。</translation>
    </message>
    <message>
      <location filename="../src/chatsession.cpp" line="141" />
      <source>the task was finished by the user</source>
      <translation>任务由用户结束</translation>
    </message>
  </context>
  <context>
    <name>ChatTextView</name>
    <message>
      <location filename="../src/conversationwidget.cpp" line="230" />
      <source>Open</source>
      <translation>打开</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="232" />
      <location filename="../src/conversationwidget.cpp" line="329" />
      <source>Location</source>
      <translation>位置</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="235" />
      <location filename="../src/conversationwidget.cpp" line="332" />
      <source>Copy path</source>
      <translation>复制路径</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="237" />
      <source>Copy</source>
      <translation>复制</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="327" />
      <source>Open file</source>
      <translation>打开文件</translation>
    </message>
  </context>
  <context>
    <name>ComposerInput</name>
    <message>
      <source>Off</source>
      <translation>关闭</translation>
    </message>
    <message>
      <source>Low</source>
      <translation>低</translation>
    </message>
    <message>
      <source>Medium</source>
      <translation>中</translation>
    </message>
    <message>
      <source>High</source>
      <translation>高</translation>
    </message>
    <message>
      <source>Max</source>
      <translation>最高</translation>
    </message>
    <message>
      <source>Thinking level: %1</source>
      <translation>思考级别：%1</translation>
    </message>
    <message>
      <source>This model does not support thinking level control</source>
      <translation>此模型不支持思考级别控制</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="472" />
      <source>Attach file</source>
      <translation>附加文件</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="475" />
      <source>Create schema</source>
      <translation>创建方案</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="476" />
      <source>Build the required command schema and insert it at the start of the request</source>
      <translation>构建所需的命令方案，并插入到请求开头</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="479" />
      <location filename="../src/composerinput.cpp" line="602" />
      <source>Current branch</source>
      <translation>当前分支</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="484" />
      <source>Actions</source>
      <translation>操作</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="485" />
      <source>Commit…</source>
      <translation>提交…</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="486" />
      <source>Push</source>
      <translation>推送</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="487" />
      <source>Pull</source>
      <translation>拉取</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="488" />
      <source>Create branch…</source>
      <translation>新建分支…</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="489" />
      <source>Switch branch…</source>
      <translation>切换分支…</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="492" />
      <source>Repository actions</source>
      <translation>可对仓库执行的操作</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="496" />
      <source>Auto-approve</source>
      <translation>自动确认</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="497" />
      <source>Approve confirmation requests from models without asking</source>
      <translation>自动批准模型的确认请求，不再询问</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="501" />
      <source>Reasoning</source>
      <translation>推理</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="502" />
      <source>The model reasons first, then answers. On Grok 4.5 and newer, reasoning cannot be turned off: unchecking sets the lowest depth.</source>
      <translation>模型先推理再回答。Grok 4.5 及更新版本无法完全关闭推理：取消勾选时使用最低深度。</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="506" />
      <source>Stop</source>
      <translation>停止</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="507" />
      <source>Stop work in all chats</source>
      <translation>停止所有聊天中的工作</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="512" />
      <location filename="../src/composerinput.cpp" line="513" />
      <source>Send</source>
      <translation>发送</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="523" />
      <source>Auto</source>
      <translation>自动</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="930" />
      <source>Failed to save the clipboard attachment.</source>
      <translation>无法保存剪贴板中的附件。</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="943" />
      <source>The screenshot and the long text were attached as files.</source>
      <translation>图片和长文本已作为文件附上。</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="945" />
      <source>The clipboard screenshot was attached.</source>
      <translation>已附上剪贴板中的图片。</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="947" />
      <source>The long text was attached as a file.</source>
      <translation>长文本已作为文件附上。</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="1181" />
      <source>Stop voice input</source>
      <translation>停止语音输入</translation>
    </message>
    <message>
      <location filename="../src/composerinput.cpp" line="1181" />
      <location filename="../src/composerinput.cpp" line="1182" />
      <location filename="../src/composerinput.cpp" line="1212" />
      <location filename="../src/composerinput.cpp" line="1233" />
      <source>Voice input</source>
      <translation>语音输入</translation>
    </message>
    <message>
      <source>Request with attachments</source>
      <translation>带附件的请求</translation>
    </message>
    <message>
      <source>%1 files</source>
      <translation>文件：%1</translation>
    </message>
  </context>
  <context>
    <name>ConversationWidget</name>
    <message>
      <location filename="../src/conversationwidget.cpp" line="862" />
      <location filename="../src/conversationwidget.cpp" line="971" />
      <source>Message…  Enter — send, Shift+Enter — new line</source>
      <translation>消息…  Enter — 发送，Shift+Enter — 换行</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="866" />
      <location filename="../src/conversationwidget.cpp" line="957" />
      <location filename="../src/conversationwidget.cpp" line="987" />
      <location filename="../src/conversationwidget.cpp" line="1460" />
      <source>Send</source>
      <translation>发送</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="867" />
      <location filename="../src/conversationwidget.cpp" line="960" />
      <source>Auto-approve</source>
      <translation>自动确认</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="869" />
      <location filename="../src/conversationwidget.cpp" line="962" />
      <source>Approve confirmation requests from models without asking</source>
      <translation>自动批准模型的确认请求，不再询问</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="871" />
      <location filename="../src/conversationwidget.cpp" line="966" />
      <source>Stop</source>
      <translation>停止</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="873" />
      <location filename="../src/conversationwidget.cpp" line="967" />
      <source>Stop work in all chats</source>
      <translation>停止所有聊天中的工作</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="904" />
      <location filename="../src/conversationwidget.cpp" line="983" />
      <location filename="../src/conversationwidget.cpp" line="1455" />
      <source>Console input…</source>
      <translation>控制台输入…</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="908" />
      <location filename="../src/conversationwidget.cpp" line="973" />
      <location filename="../src/conversationwidget.cpp" line="1417" />
      <source>Allow</source>
      <translation>允许</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="909" />
      <location filename="../src/conversationwidget.cpp" line="976" />
      <location filename="../src/conversationwidget.cpp" line="1421" />
      <location filename="../src/conversationwidget.cpp" line="1507" />
      <source>Always</source>
      <translation>始终</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="910" />
      <location filename="../src/conversationwidget.cpp" line="977" />
      <source>Allow this program across the whole app, while the paths and action stay inside the project directory</source>
      <translation>在路径与操作仍位于项目目录内时，于整个应用中允许该程序</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="912" />
      <location filename="../src/conversationwidget.cpp" line="981" />
      <location filename="../src/conversationwidget.cpp" line="1424" />
      <source>Deny</source>
      <translation>拒绝</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="952" />
      <source>Report to parent</source>
      <translation>向父级报告</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="953" />
      <source>Interrupt work and immediately send the current report to the parent.</source>
      <translation>中断工作并立即把当前报告发给父级。</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="989" />
      <location filename="../src/conversationwidget.cpp" line="1464" />
      <source>Skip</source>
      <translation>跳过</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1253" />
      <source>You</source>
      <translation>您</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1262" />
      <source>Assistant</source>
      <translation>助手</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1277" />
      <location filename="../src/conversationwidget.cpp" line="1320" />
      <source>Task</source>
      <translation>任务</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1279" />
      <location filename="../src/conversationwidget.cpp" line="1323" />
      <source>Clarification</source>
      <translation>确认</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1281" />
      <location filename="../src/conversationwidget.cpp" line="1326" />
      <source>Group</source>
      <translation>群组</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1287" />
      <location filename="../src/conversationwidget.cpp" line="1334" />
      <source>Function</source>
      <translation>函数</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1289" />
      <location filename="../src/conversationwidget.cpp" line="1331" />
      <source>Function (error)</source>
      <translation>函数（错误）</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1291" />
      <location filename="../src/conversationwidget.cpp" line="1338" />
      <source>Note</source>
      <translation>备注</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1293" />
      <location filename="../src/conversationwidget.cpp" line="1341" />
      <source>Context</source>
      <translation>上下文</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1295" />
      <location filename="../src/conversationwidget.cpp" line="1344" />
      <source>Error</source>
      <translation>错误</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1415" />
      <source>Allow this action?
%1</source>
      <translation>允许此操作？
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1451" />
      <source>The command is waiting for console input:
%1</source>
      <translation>命令正在等待控制台输入：
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1475" />
      <source>Clarification:
%1</source>
      <translation>补充说明：
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1479" />
      <source>Answer…</source>
      <translation>回答…</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1484" />
      <source>Answer</source>
      <translation>回答</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1488" />
      <source>Cancel</source>
      <translation>取消</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1500" />
      <source>Work was interrupted. You can continue or finish this worker.
%1</source>
      <translation>工作已中断。可以继续或结束此工作器。
%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1503" />
      <location filename="../src/conversationwidget.cpp" line="1567" />
      <source>Continue</source>
      <translation>继续</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1510" />
      <location filename="../src/conversationwidget.cpp" line="1533" />
      <location filename="../src/conversationwidget.cpp" line="1571" />
      <source>Finish</source>
      <translation>结束</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1525" />
      <source>Function call budget exhausted (%1).
Reset the limits and continue or finish?</source>
      <translation>函数调用预算已用尽（%1）。
要重置限制并继续，还是结束？</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1529" />
      <location filename="../src/conversationwidget.cpp" line="1548" />
      <source>Reset limits</source>
      <translation>重置限额</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1552" />
      <source>Forbid</source>
      <translation>禁止</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="1985" />
      <location filename="../src/conversationwidget.cpp" line="2116" />
      <location filename="../src/conversationwidget.cpp" line="2484" />
      <source>Waiting for model response</source>
      <translation>等待模型回复</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2048" />
      <source>%1 min %2 s</source>
      <translation>%1 分 %2 秒</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2050" />
      <source>%1 s</source>
      <translation>%1 秒</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2114" />
      <source>Compressing context</source>
      <translation>上下文压缩</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2195" />
      <source>Your turn in the discussion</source>
      <translation>讨论中轮到您</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2197" />
      <source>A vote is required</source>
      <translation>需要投票</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2199" />
      <source>The group reached a decision</source>
      <translation>群组已达成共识</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2202" />
      <source>Waiting for a turn</source>
      <translation>等待轮次</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2378" />
      <source>Running function %1</source>
      <translation>正在执行函数 %1</translation>
    </message>
    <message>
      <source>Child worker answer</source>
      <translation>子工作器的回答</translation>
    </message>
    <message>
      <source>Forwarded context between workers</source>
      <translation>工作器之间转发的上下文</translation>
    </message>
  </context>
  <context>
    <name>DeepSeekClient</name>
    <message>
      <location filename="../src/deepseekclient.cpp" line="41" />
      <source>No DeepSeek API key set.</source>
      <translation>未设置 DeepSeek API 密钥。</translation>
    </message>
    <message>
      <location filename="../src/deepseekclient.cpp" line="50" />
      <source>HTTP 402: no funds on the DeepSeek account. Top up your balance: https://platform.deepseek.com/top_up</source>
      <translation>HTTP 402：DeepSeek 账户没有余额。请充值：https://platform.deepseek.com/top_up</translation>
    </message>
    <message>
      <location filename="../src/deepseekclient.cpp" line="55" />
      <source>HTTP %1: the DeepSeek server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1：DeepSeek 服务器暂时不可用，请稍后重试。</translation>
    </message>
  </context>
  <context>
    <name>GraphThumb</name>
    <message>
      <location filename="../src/graphthumb.cpp" line="19" />
      <source>Open worker graph</source>
      <translation>打开工作者结构</translation>
    </message>
    <message>
      <location filename="../src/graphthumb.cpp" line="53" />
      <source>Graph</source>
      <translation>结构</translation>
    </message>
  </context>
  <context>
    <name>GroqClient</name>
    <message>
      <location filename="../src/groqclient.cpp" line="51" />
      <source>No Groq API key set. Create a key: https://console.groq.com/keys</source>
      <translation>未设置 Groq API 密钥。创建密钥：https://console.groq.com/keys</translation>
    </message>
    <message>
      <location filename="../src/groqclient.cpp" line="60" />
      <source>HTTP 429: Groq limit reached, wait and retry. Limits: https://console.groq.com/settings/limits</source>
      <translation>HTTP 429：Groq 限额已用尽，请稍后再试。限额：https://console.groq.com/settings/limits</translation>
    </message>
    <message>
      <location filename="../src/groqclient.cpp" line="65" />
      <source>HTTP %1: the Groq server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1：Groq 服务器暂时不可用，请稍后重试。</translation>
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
      <translation>思考中 . . .</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="322" />
      <location filename="../src/journalwidget.cpp" line="841" />
      <location filename="../src/journalwidget.cpp" line="910" />
      <source>Chat</source>
      <translation>聊天</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="404" />
      <source>reading file</source>
      <translation>读取文件</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="406" />
      <source>writing file</source>
      <translation>写入文件</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="408" />
      <source>replacing in file</source>
      <translation>文件内替换</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="410" />
      <source>file</source>
      <translation>文件</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="412" />
      <source>listing directory</source>
      <translation>浏览目录</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="414" />
      <source>searching the project</source>
      <translation>在项目中搜索</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="416" />
      <source>searching in files</source>
      <translation>在文件中查找</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="418" />
      <source>web search</source>
      <translation>网络搜索</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="420" />
      <source>reading page</source>
      <translation>阅读页面</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="422" />
      <source>PDF text</source>
      <translation>PDF 文本</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="424" />
      <source>PDF page image</source>
      <translation>PDF 页面图片</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="426" />
      <source>command</source>
      <translation>命令</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="428" />
      <source>completing task</source>
      <translation>完成任务</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="430" />
      <source>plan</source>
      <translation>计划</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="432" />
      <source>Clarification</source>
      <translation>确认</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="434" />
      <source>listing tools</source>
      <translation>工具列表</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="436" />
      <source>listing workers</source>
      <translation>工作者列表</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="439" />
      <source>delegation</source>
      <translation>委派</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="441" />
      <source>group message</source>
      <translation>小组发言</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="443" />
      <source>Function</source>
      <translation>函数</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="587" />
      <source>Turn in the group discussion</source>
      <translation>群组讨论轮次</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="589" />
      <source>Vote in the group</source>
      <translation>群组投票</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="591" />
      <source>The group reached a decision</source>
      <translation>群组已达成共识</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="594" />
      <source>Waiting for a turn in the group</source>
      <translation>等待群组轮次</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="622" />
      <source>Tool: </source>
      <translation>工具：</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="655" />
      <location filename="../src/journalwidget.cpp" line="658" />
      <source>Worker</source>
      <translation>工作者</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="927" />
      <location filename="../src/journalwidget.cpp" line="967" />
      <location filename="../src/journalwidget.cpp" line="1027" />
      <source>User</source>
      <translation>用户</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="929" />
      <source>Group</source>
      <translation>群组</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="931" />
      <source>Parent</source>
      <translation>父级</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="979" />
      <source>Note</source>
      <translation>备注</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="996" />
      <source>Error</source>
      <translation>错误</translation>
    </message>
    <message>
      <location filename="../src/journalwidget.cpp" line="1065" />
      <source>Compressing context</source>
      <translation>上下文压缩</translation>
    </message>
    <message>
      <source>clarification</source>
      <translation>澄清</translation>
    </message>
    <message>
      <source>compressing context</source>
      <translation>压缩上下文</translation>
    </message>
    <message>
      <source>function</source>
      <translation>函数</translation>
    </message>
    <message>
      <source>worker</source>
      <translation>工作者</translation>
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
      <translation>打开或创建项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="801" />
      <location filename="../src/mainwindow.cpp" line="5633" />
      <location filename="../src/mainwindow.cpp" line="5650" />
      <source>Saving…</source>
      <translation>正在保存…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="834" />
      <source>Loading project</source>
      <translation>正在加载项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="839" />
      <location filename="../src/mainwindow.cpp" line="1765" />
      <source>Done</source>
      <translation>完成</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="901" />
      <location filename="../src/mainwindow.cpp" line="977" />
      <location filename="../src/mainwindow.cpp" line="4197" />
      <location filename="../src/mainwindow.cpp" line="4899" />
      <location filename="../src/mainwindow.cpp" line="5010" />
      <location filename="../src/mainwindow.cpp" line="5072" />
      <source>Clear all</source>
      <translation>全部清除</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="902" />
      <source>Clear the project to a freshly created state?
Chats, workers, session log, knowledge base, token statistics, and project settings in ___project___
will be deleted (presets and permissions will be taken again
from the program settings). The working folder sources and
API keys will not change.</source>
      <translation>将项目清除到刚创建的状态？
___project___ 中的聊天、工作器、会话日志、知识库、token 统计和项目设置
将被删除（预设和权限将重新取自
程序设置）。工作文件夹的源码和
API 密钥不会改变。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="910" />
      <source>Clear</source>
      <translation>清除</translation>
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
      <translation>取消</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="978" />
      <source>Could not remove the ___project___ folder.
Close programs that are holding the project files and try again.</source>
      <translation>无法删除 ___project___ 文件夹。
请关闭占用项目文件的程序后重试。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="981" />
      <location filename="../src/mainwindow.cpp" line="1247" />
      <location filename="../src/mainwindow.cpp" line="1292" />
      <location filename="../src/mainwindow.cpp" line="1367" />
      <location filename="../src/mainwindow.cpp" line="1383" />
      <location filename="../src/mainwindow.cpp" line="1515" />
      <source>OK</source>
      <translation>确定</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1021" />
      <source>Project cleared — just like a freshly created one.</source>
      <translation>项目已清空 —— 就像刚创建的一样。</translation>
    </message>
    <message>
      <source>Project load finished</source>
      <translation>项目加载完成</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1159" />
      <source>Opening project</source>
      <translation>正在打开项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4876" />
      <source>File</source>
      <translation>文件</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1194" />
      <source>File tree</source>
      <translation>文件树</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1202" />
      <source>Restoring workers</source>
      <translation>正在恢复执行器</translation>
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
      <translation>日志</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1242" />
      <location filename="../src/mainwindow.cpp" line="1289" />
      <source>Open project</source>
      <translation>打开项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1243" />
      <source>The project is no longer available:
%1
The folder was deleted or has no ___project___.</source>
      <translation>项目已不可用：
%1
文件夹已删除或其中没有 ___project___。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1279" />
      <source>Open project — ___project___ folder</source>
      <translation>打开项目 —— ___project___ 文件夹</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1290" />
      <source>Choose the ___project___ folder or a directory that already contains it.</source>
      <translation>选择 ___project___ 文件夹，或已包含它的目录。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1333" />
      <source>New directory — where to create</source>
      <translation>新目录 —— 创建位置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1339" />
      <location filename="../src/mainwindow.cpp" line="1364" />
      <location filename="../src/mainwindow.cpp" line="1380" />
      <location filename="../src/mainwindow.cpp" line="4879" />
      <location filename="../src/mainwindow.cpp" line="5002" />
      <source>New directory</source>
      <translation>新目录</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1340" />
      <source>Folder name:</source>
      <translation>文件夹名称：</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1342" />
      <location filename="../src/mainwindow.cpp" line="7467" />
      <source>Create</source>
      <translation>创建</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1365" />
      <source>Invalid folder name.</source>
      <translation>文件夹名称无效。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1381" />
      <source>Failed to create the folder.</source>
      <translation>创建文件夹失败。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1399" />
      <source>New project — working folder</source>
      <translation>新项目 —— 工作区</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1421" />
      <location filename="../src/mainwindow.cpp" line="1511" />
      <location filename="../src/mainwindow.cpp" line="4878" />
      <location filename="../src/mainwindow.cpp" line="5000" />
      <source>New project</source>
      <translation>新项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1422" />
      <source>This folder already has a project (___project___).
Delete it and start over? Chats and project settings will be lost.</source>
      <translation>此文件夹中已有一个项目（___project___）。
删除它并重新开始？聊天和项目设置将丢失。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1424" />
      <location filename="../src/mainwindow.cpp" line="2529" />
      <location filename="../src/mainwindow.cpp" line="2553" />
      <location filename="../src/mainwindow.cpp" line="6352" />
      <source>Delete</source>
      <translation>删除</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1457" />
      <source>Stopping workers before switching projects…</source>
      <translation>切换项目前正在停止执行器…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1512" />
      <source>Failed to remove the ___project___ folder.
Close programs that hold the project files, then try again.</source>
      <translation>无法删除 ___project___ 文件夹。
请关闭占用项目文件的程序后重试。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1675" />
      <location filename="../src/mainwindow.cpp" line="1680" />
      <location filename="../src/mainwindow.cpp" line="2197" />
      <location filename="../src/mainwindow.cpp" line="2258" />
      <source>User</source>
      <translation>用户</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1763" />
      <location filename="../src/mainwindow.cpp" line="1764" />
      <source>Request to the model...</source>
      <translation>正在请求模型...</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1790" />
      <source>Response tokens: prompt %1, completion %2, total %3</source>
      <translation>响应 token：提示 %1，补全 %2，合计 %3</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1795" />
      <source> (from cache %1)</source>
      <translation> （来自缓存 %1）</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1805" />
      <location filename="../src/mainwindow.cpp" line="1818" />
      <location filename="../src/mainwindow.cpp" line="2989" />
      <location filename="../src/mainwindow.cpp" line="4981" />
      <location filename="../src/mainwindow.cpp" line="5065" />
      <source>Statistics</source>
      <translation>统计</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1806" />
      <source>Reset the token, request, and work-time counters of this project?
The overall app statistics will not change.</source>
      <translation>重置此项目的 token、请求和工作时间计数？
程序的整体统计不会改变。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1808" />
      <location filename="../src/mainwindow.cpp" line="1821" />
      <source>Reset</source>
      <translation>重置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1819" />
      <source>Reset the overall statistics across all projects, including work time?
The counters of the open project will not change.</source>
      <translation>重置所有项目的整体统计（包括工作时间）？
当前打开项目的计数不会改变。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1838" />
      <source>Project statistics reset</source>
      <translation>项目统计已重置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1841" />
      <source>Project: %1 requests, prompt %2, completion %3, total %4</source>
      <translation>项目：%1 次请求，提示 %2，补全 %3，合计 %4</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1851" />
      <source>Overall statistics reset</source>
      <translation>总体统计已重置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="1854" />
      <source>Total: %1 requests, prompt %2, completion %3, total %4</source>
      <translation>总计：%1 次请求，提示 %2，补全 %3，合计 %4</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2020" />
      <source>Continue</source>
      <translation>继续</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2116" />
      <source>Chat</source>
      <translation>聊天</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2121" />
      <source>Tool: %1</source>
      <translation>工具：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2122" />
      <source>Tool</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2127" />
      <location filename="../src/mainwindow.cpp" line="4201" />
      <location filename="../src/mainwindow.cpp" line="4920" />
      <location filename="../src/mainwindow.cpp" line="5018" />
      <location filename="../src/mainwindow.cpp" line="5077" />
      <source>Main chat</source>
      <translation>主聊天</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2129" />
      <source>Executor</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2131" />
      <source> · interlocutor</source>
      <translation> · 对话者</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2133" />
      <source> · group leader</source>
      <translation> · 组长</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2175" />
      <source>Waiting for child workers</source>
      <translation>等待子执行器</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2178" />
      <source>Waiting for user permission</source>
      <translation>等待用户授权</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2181" />
      <source>Waiting for user decision</source>
      <translation>等待用户决定</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2184" />
      <source>Queued: all worker slots are busy</source>
      <translation>排队中：所有执行器槽位已占满</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2193" />
      <location filename="../src/mainwindow.cpp" line="5138" />
      <source>You</source>
      <translation>您</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2263" />
      <source>Created</source>
      <translation>已创建</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2264" />
      <source>New worker</source>
      <translation>新建工作者</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2454" />
      <source>Worker stopped: %1</source>
      <translation>执行器已停止：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2466" />
      <source>Report sent to parent: %1</source>
      <translation>报告已发送给上级：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2482" />
      <source>Model profile not found</source>
      <translation>未找到模型配置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2512" />
      <source>Model profile: %1 → %2 (%3)</source>
      <translation>模型配置：%1 → %2（%3）</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2524" />
      <source>Delete tool "%1"?</source>
      <translation>删除工具“%1”？</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2526" />
      <source>

The tool is currently busy or has a queue: waiting workers will be rejected.</source>
      <translation>

工具当前忙或队列未空：等待中的工作器将被拒绝。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2528" />
      <source>Delete tool</source>
      <translation>删除工具</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2533" />
      <location filename="../src/mainwindow.cpp" line="2564" />
      <source>Deleted</source>
      <translation>已删除</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2534" />
      <source>Tool deleted by the user</source>
      <translation>工具已被用户删除</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2549" />
      <source>Remove worker "%1" from the graph?
Child workers will be removed and the chat will close.</source>
      <translation>从图中移除工作器 “%1”？
子工作器将被移除，聊天将关闭。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2552" />
      <source>Delete worker</source>
      <translation>删除工作者</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2565" />
      <source>Worker removed from the graph by the user</source>
      <translation>执行器已被用户从图中移除</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2583" />
      <source>Confirmation request</source>
      <translation>确认请求</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2621" />
      <source>Clarification</source>
      <translation>确认</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2621" />
      <source>Command waiting for input</source>
      <translation>命令正在等待输入</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2648" />
      <source>Subtree budget</source>
      <translation>子树预算</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2683" />
      <source>Function budget</source>
      <translation>函数预算</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2684" />
      <source>Function call limit exhausted. A decision is needed.</source>
      <translation>函数调用次数上限已用尽。需要做出决定。</translation>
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
      <translation>团队</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2775" />
      <location filename="../src/mainwindow.cpp" line="4909" />
      <location filename="../src/mainwindow.cpp" line="5039" />
      <location filename="../src/mainwindow.cpp" line="5121" />
      <location filename="../src/mainwindow.cpp" line="6038" />
      <location filename="../src/mainwindow.cpp" line="6040" />
      <source>Settings</source>
      <translation>设置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2786" />
      <location filename="../src/mainwindow.cpp" line="6046" />
      <location filename="../src/mainwindow.cpp" line="6048" />
      <source>project settings</source>
      <translation>项目设置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2998" />
      <source>Total</source>
      <translation>总计</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3003" />
      <location filename="../src/mainwindow.cpp" line="3020" />
      <source>Work time</source>
      <translation>工时</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3009" />
      <source>Current project</source>
      <translation>当前项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3021" />
      <source>Files changed</source>
      <translation>已更改文件</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3022" />
      <source>Lines added</source>
      <translation>新增行</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3023" />
      <source>Lines removed</source>
      <translation>删除行</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3024" />
      <source>Open chats</source>
      <translation>打开的聊天</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3025" />
      <source>Workers</source>
      <translation>工作单元</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3026" />
      <source>Programs in "always"</source>
      <translation>“始终”规则中的程序</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3040" />
      <source>No project open</source>
      <translation>未打开项目</translation>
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
      <translation>关闭</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3066" />
      <source>Reset project</source>
      <translation>重置项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3068" />
      <source>Reset overall</source>
      <translation>重置总体</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3232" />
      <source>File is not suitable as a reference for this model: %1</source>
      <translation>该文件不适合作为此模型的参考文件：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3300" />
      <source>Image too large for inline: %1 — path only.</source>
      <translation>图片过大，无法内嵌：%1 —— 仅显示路径。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3333" />
      <source>Audio too large for inline: %1 — path only.</source>
      <translation>音频过大，无法内嵌：%1 —— 仅显示路径。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3466" />
      <source>Analyze the attached audio and complete the task.</source>
      <translation>分析附加的音频并完成任务。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3469" />
      <source>Analyze the attached image and complete the task.</source>
      <translation>分析附加的图片并完成任务。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3471" />
      <source>Consider the contents of the attached files and complete the task.</source>
      <translation>参考附加文件的内容并完成任务。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3519" />
      <source>This model does not accept reference files.</source>
      <translation>该模型不接受参考文件。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3523" />
      <location filename="../src/mainwindow.cpp" line="3534" />
      <source>Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp)</source>
      <translation>图片 (*.png *.jpg *.jpeg *.webp *.gif *.bmp)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3525" />
      <location filename="../src/mainwindow.cpp" line="3537" />
      <source>Audio (*.wav *.mp3 *.m4a *.ogg *.flac *.aac *.webm)</source>
      <translation>音频 (*.wav *.mp3 *.m4a *.ogg *.flac *.aac *.webm)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3527" />
      <location filename="../src/mainwindow.cpp" line="3539" />
      <source>Video (*.mp4 *.webm *.mov *.mkv *.avi)</source>
      <translation>视频 (*.mp4 *.webm *.mov *.mkv *.avi)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3540" />
      <location filename="../src/mainwindow.cpp" line="3543" />
      <source>All files (*.*)</source>
      <translation>所有文件 (*.*)</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3547" />
      <source>Attach files</source>
      <translation>附加文件</translation>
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
      <translation>没有打开的项目。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3619" />
      <location filename="../src/mainwindow.cpp" line="3628" />
      <location filename="../src/mainwindow.cpp" line="3770" />
      <location filename="../src/mainwindow.cpp" line="3844" />
      <location filename="../src/mainwindow.cpp" line="3897" />
      <location filename="../src/mainwindow.cpp" line="3967" />
      <source>File not found: %1</source>
      <translation>未找到文件：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3633" />
      <source>Failed to open file: %1</source>
      <translation>打开文件失败：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3778" />
      <location filename="../src/mainwindow.cpp" line="3852" />
      <location filename="../src/mainwindow.cpp" line="3905" />
      <location filename="../src/mainwindow.cpp" line="3975" />
      <source>Failed to read %1: %2</source>
      <translation>读取 %1 失败：%2</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3787" />
      <source>Empty audio file: %1</source>
      <translation>音频文件为空：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3861" />
      <location filename="../src/mainwindow.cpp" line="3914" />
      <source>Empty file: %1</source>
      <translation>文件为空：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3871" />
      <source>Binary file, cannot be embedded as text: %1</source>
      <translation>二进制文件，无法作为文本内嵌：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="3984" />
      <source>Empty image: %1</source>
      <translation>图片为空：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4028" />
      <source>Image format is not supported: %1</source>
      <translation>不支持该图片格式：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4077" />
      <source>Failed to create the project tmp.</source>
      <translation>无法创建项目的临时文件夹。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4093" />
      <source>Failed to copy the file into the project.</source>
      <translation>无法将文件复制到项目中。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4191" />
      <location filename="../src/mainwindow.cpp" line="5104" />
      <source>Panel</source>
      <translation>面板</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4198" />
      <location filename="../src/mainwindow.cpp" line="5073" />
      <source>Reset the project to a freshly created state: chats, workers, journal, knowledge, and ___project___ settings.</source>
      <translation>将项目重置为刚创建的状态：聊天、执行器、日志、知识和 ___project___ 设置。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4202" />
      <location filename="../src/mainwindow.cpp" line="5078" />
      <source>Open main chat</source>
      <translation>打开主聊天</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4206" />
      <location filename="../src/mainwindow.cpp" line="5083" />
      <source>Open command diagram</source>
      <translation>打开命令图</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4210" />
      <location filename="../src/mainwindow.cpp" line="5088" />
      <source>Open the journal: a summary feed of the project's chats (the last 100 entries are kept)</source>
      <translation>打开日志：项目聊天的汇总流（仅保留最后 100 条）</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4216" />
      <location filename="../src/mainwindow.cpp" line="5092" />
      <source>Previous confirmation</source>
      <translation>上一个确认</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4217" />
      <location filename="../src/mainwindow.cpp" line="5093" />
      <source>Go to the previous confirmation request</source>
      <translation>转到上一个确认请求</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4222" />
      <location filename="../src/mainwindow.cpp" line="5097" />
      <source>Next confirmation</source>
      <translation>下一个确认</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4223" />
      <location filename="../src/mainwindow.cpp" line="5098" />
      <source>Go to the next confirmation request</source>
      <translation>转到下一个确认请求</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4251" />
      <source>Message to the main chat…  Enter — send, Shift+Enter — new line</source>
      <translation>向主聊天发送消息…  Enter —— 发送，Shift+Enter —— 换行</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4374" />
      <location filename="../src/mainwindow.cpp" line="4473" />
      <location filename="../src/windowchrome.cpp" line="404" />
      <location filename="../src/windowchrome.cpp" line="980" />
      <source>Minimize window</source>
      <translation>最小化窗口</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4375" />
      <location filename="../src/mainwindow.cpp" line="4404" />
      <location filename="../src/mainwindow.cpp" line="4474" />
      <location filename="../src/windowchrome.cpp" line="405" />
      <source>Maximize window</source>
      <translation>最大化窗口</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4404" />
      <location filename="../src/mainwindow.cpp" line="4474" />
      <source>Restore window</source>
      <translation>还原窗口</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4882" />
      <location filename="../src/mainwindow.cpp" line="5004" />
      <source>Existing directory</source>
      <translation>已存在的目录</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4886" />
      <location filename="../src/mainwindow.cpp" line="4998" />
      <source>Open…</source>
      <translation>打开…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4890" />
      <location filename="../src/mainwindow.cpp" line="5006" />
      <source>Open last project</source>
      <translation>打开上一个项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4893" />
      <location filename="../src/mainwindow.cpp" line="5008" />
      <source>Recent projects</source>
      <translation>最近的项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4904" />
      <location filename="../src/mainwindow.cpp" line="5012" />
      <source>Balance…</source>
      <translation>余额…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4914" />
      <location filename="../src/mainwindow.cpp" line="5014" />
      <source>Exit</source>
      <translation>退出</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4918" />
      <location filename="../src/mainwindow.cpp" line="5016" />
      <source>Window</source>
      <translation>窗口</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4929" />
      <source>Terminal</source>
      <translation>终端</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4932" />
      <location filename="../src/mainwindow.cpp" line="5024" />
      <source>Worker</source>
      <translation>工作者</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4933" />
      <location filename="../src/mainwindow.cpp" line="5027" />
      <source>Compress context</source>
      <translation>压缩上下文</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4935" />
      <location filename="../src/mainwindow.cpp" line="5029" />
      <source>Condense the old history into a short summary, so the conversation can continue within the model window.</source>
      <translation>将旧历史压缩为简短摘要，使对话能在模型窗口内继续。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4939" />
      <location filename="../src/mainwindow.cpp" line="5034" />
      <source>Abort</source>
      <translation>中止</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4941" />
      <location filename="../src/mainwindow.cpp" line="5036" />
      <source>Force-stop this worker, including a stuck command.</source>
      <translation>强制停止该执行器，包括卡死的命令。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4944" />
      <source>Report to parent</source>
      <translation>向父级报告</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4946" />
      <source>Abort the work and immediately send the current report to the parent.</source>
      <translation>中止工作并立即把当前报告发送给上级。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4951" />
      <location filename="../src/mainwindow.cpp" line="5041" />
      <source>Project</source>
      <translation>项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4953" />
      <location filename="../src/mainwindow.cpp" line="5043" />
      <source>Create diagram</source>
      <translation>创建图</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4957" />
      <location filename="../src/mainwindow.cpp" line="5045" />
      <source>My diagram</source>
      <translation>我的图</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4961" />
      <location filename="../src/mainwindow.cpp" line="5047" />
      <location filename="../src/mainwindow.cpp" line="5127" />
      <source>Project settings…</source>
      <translation>项目设置…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4965" />
      <location filename="../src/mainwindow.cpp" line="5049" />
      <location filename="../src/mainwindow.cpp" line="7220" />
      <location filename="../src/mainwindow.cpp" line="7415" />
      <source>Version control</source>
      <translation>版本控制</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4966" />
      <location filename="../src/mainwindow.cpp" line="5051" />
      <source>Commit…</source>
      <translation>提交…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4968" />
      <location filename="../src/mainwindow.cpp" line="5053" />
      <source>Push</source>
      <translation>推送</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4970" />
      <location filename="../src/mainwindow.cpp" line="5055" />
      <source>Pull</source>
      <translation>拉取</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4972" />
      <location filename="../src/mainwindow.cpp" line="5057" />
      <source>Create branch…</source>
      <translation>新建分支…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4974" />
      <location filename="../src/mainwindow.cpp" line="5059" />
      <source>Switch branch…</source>
      <translation>切换分支…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4977" />
      <location filename="../src/mainwindow.cpp" line="5061" />
      <location filename="../src/mainwindow.cpp" line="7551" />
      <source>Add</source>
      <translation>添加</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4980" />
      <location filename="../src/mainwindow.cpp" line="5063" />
      <source>Help</source>
      <translation>帮助</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4984" />
      <location filename="../src/mainwindow.cpp" line="5067" />
      <source>Check for updates</source>
      <translation>检查更新</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="4986" />
      <location filename="../src/mainwindow.cpp" line="5069" />
      <source>About…</source>
      <translation>关于…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5074" />
      <location filename="../src/mainwindow.cpp" line="5167" />
      <source>License…</source>
      <translation>许可证…</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5283" />
      <source>Project work time: model requests and function calls</source>
      <translation>项目工时：模型请求和函数调用</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5288" />
      <source>Files changed: %1</source>
      <translation>已更改文件：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5290" />
      <source>Lines added: %1</source>
      <translation>新增行：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5292" />
      <source>Lines removed: %1</source>
      <translation>删除行：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5524" />
      <source>Loading chats</source>
      <translation>正在加载聊天</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5876" />
      <source>Loading</source>
      <translation>正在加载</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="5926" />
      <source>Counting file changes</source>
      <translation>正在统计文件更改</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6256" />
      <source>Chat %1</source>
      <translation>聊天 %1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6345" />
      <source>The project settings have worker presets that reference model profiles that do not exist in the program settings:

%1

Delete these presets from the project settings?</source>
      <translation>项目设置中的工作器预设引用了程序设置中不存在的模型配置：

%1

要从项目设置中删除这些预设吗？</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6351" />
      <source>Missing model profiles</source>
      <translation>缺失的模型配置</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6352" />
      <source>Keep</source>
      <translation>保留</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6449" />
      <source>No recent projects</source>
      <translation>没有最近的项目</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6883" />
      <source>Auto</source>
      <translation>自动</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6886" />
      <source>Model: %1
Inputs: %2</source>
      <translation>模型：%1
输入：%2</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6888" />
      <source>(not set)</source>
      <translation>（未设置）</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6900" />
      <source>image</source>
      <translation>图片</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6902" />
      <source>Audio</source>
      <translation>音频</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6904" />
      <source>Video</source>
      <translation>视频</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6907" />
      <source>
References: %1</source>
      <translation>
参考：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6916" />
      <source>No chief manager — sending will create a chat</source>
      <translation>没有总负责人 —— 发送后将创建聊天</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6918" />
      <source>Message to the chief manager… Enter — send, Shift+Enter — line, drop files here</source>
      <translation>向总负责人发送消息… Enter —— 发送，Shift+Enter —— 换行，可把文件拖到这里</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="6937" />
      <source>Stopped in all chats</source>
      <translation>已在所有聊天中停止</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7217" />
      <source>Done.</source>
      <translation>完成。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7217" />
      <source>The Git command finished with an error.</source>
      <translation>Git 命令执行失败。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7354" />
      <location filename="../src/mainwindow.cpp" line="7357" />
      <location filename="../src/mainwindow.cpp" line="7387" />
      <source>Commit</source>
      <translation>提交</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7355" />
      <source>Changes to files that Git already tracks will be recorded. New untracked files are not included in this commit.</source>
      <translation>Git 已跟踪文件中的更改会被记录。新的未跟踪文件不会包含在此次提交中。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7372" />
      <source>Failed to write the commit message.</source>
      <translation>写入提交信息失败。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7388" />
      <source>Nothing to commit.</source>
      <translation>没有可提交的内容。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7416" />
      <source>The branch has no remote copy. Push it to origin and remember the link?</source>
      <translation>该分支没有远程副本。要推送到 origin 并记住链接吗？</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7419" />
      <source>Push to origin</source>
      <translation>推送到 origin</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7467" />
      <location filename="../src/mainwindow.cpp" line="7471" />
      <source>Create branch</source>
      <translation>创建分支</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7467" />
      <source>Branch name:</source>
      <translation>分支名称：</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7472" />
      <source>Invalid branch name.</source>
      <translation>分支名称无效。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7518" />
      <location filename="../src/mainwindow.cpp" line="7526" />
      <source>Switch branch</source>
      <translation>切换分支</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7519" />
      <source>No other branches.</source>
      <translation>没有其他分支。</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7526" />
      <source>Branch:</source>
      <translation>分支：</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7526" />
      <source>Switch</source>
      <translation>切换</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7546" />
      <source>Add repository</source>
      <translation>添加仓库</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="7547" />
      <source>There is no repository in the project directory. Create a Git repository in this folder?</source>
      <translation>项目目录中没有仓库。要在此文件夹中创建 Git 仓库吗？</translation>
    </message>
    <message>
      <source>Project tree</source>
      <translation>项目树</translation>
    </message>
    <message>
      <source>Project settings</source>
      <translation>项目设置</translation>
    </message>
    <message>
      <source>Local models</source>
      <translation>本地模型</translation>
    </message>
    <message>
      <source>Autocomplete request</source>
      <translation>自动补全请求</translation>
    </message>
    <message>
      <source>Autocomplete response</source>
      <translation>自动补全响应</translation>
    </message>
    <message>
      <source>New blitz project</source>
      <translation>新建闪电项目</translation>
    </message>
    <message>
      <source>Blitz list</source>
      <translation>闪电列表</translation>
    </message>
    <message>
      <source>Blitz %1</source>
      <translation>闪电 %1</translation>
    </message>
    <message>
      <source>No blitz projects yet</source>
      <translation>暂无闪电项目</translation>
    </message>
    <message>
      <source>Delete blitz project</source>
      <translation>删除闪电项目</translation>
    </message>
    <message>
      <source>Delete the blitz project "%1"?
Its folder and all files will be removed.</source>
      <translation>删除闪电项目“%1”？
其文件夹和所有文件将被删除。</translation>
    </message>
    <message>
      <source>Could not create a blitz project.
%1</source>
      <translation>无法创建闪电项目。
%1</translation>
    </message>
    <message>
      <source>Could not delete the blitz project folder.
%1</source>
      <translation>无法删除闪电项目文件夹。
%1</translation>
    </message>
    <message>
      <source>Blitz project deleted: %1</source>
      <translation>闪电项目已删除：%1</translation>
    </message>
    <message>
      <source>Rename</source>
      <translation>重命名</translation>
    </message>
    <message>
      <source>working</source>
      <translation>工作中</translation>
    </message>
    <message>
      <source>idle</source>
      <translation>空闲</translation>
    </message>
    <message>
      <source>root</source>
      <translation>根</translation>
    </message>
    <message>
      <source>child</source>
      <translation>子</translation>
    </message>
    <message>
      <source>The continuation answer was not applied: the chat was not found.</source>
      <translation>未应用继续回答：未找到聊天。</translation>
    </message>
    <message>
      <source>The answer to the interruption was not applied: the chat was not found.</source>
      <translation>未应用中断回答：未找到聊天。</translation>
    </message>
    <message>
      <source>Close project</source>
      <translation>关闭项目</translation>
    </message>
    <message>
      <source>Unique</source>
      <translation>Unique</translation>
    </message>
    <message>
      <source>Notice</source>
      <translation>提示</translation>
    </message>
    <message>
      <source>The agent is working: this message will reach it at the next step</source>
      <translation>代理正在工作：此消息将在下一步送达</translation>
    </message>
    <message>
      <source>Downloading model %1: %2%</source>
      <translation>正在下载模型 %1：%2%</translation>
    </message>
    <message>
      <source>Downloading models: %1</source>
      <translation>正在下载模型：%1</translation>
    </message>
    <message>
      <source>Model loaded: %1</source>
      <translation>模型已加载：%1</translation>
    </message>
    <message>
      <source>Model download failed: %1</source>
      <translation>模型下载失败：%1</translation>
    </message>
    <message>
      <source>Model download failed: %1: %2</source>
      <translation>模型下载失败：%1：%2</translation>
    </message>
  </context>
  <context>
    <name>BlitzProjects</name>
    <message>
      <source>Empty %1</source>
      <translation>空 %1</translation>
    </message>
  </context>
  <context>
    <name>McpHub</name>
    <message>
      <location filename="../src/mcphub.cpp" line="344" />
      <source>Specify a command.</source>
      <translation>请填写命令。</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="443" />
      <source>Specify an http or https address.</source>
      <translation>请填写 http 或 https 地址。</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="996" />
      <source>off</source>
      <translation>关闭</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="998" />
      <location filename="../src/mcphub.cpp" line="1008" />
      <source>connecting…</source>
      <translation>正在连接…</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="1003" />
      <source>no tools</source>
      <translation>没有工具</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="1004" />
      <source>%1 functions</source>
      <translation>%1 个函数</translation>
    </message>
    <message>
      <location filename="../src/mcphub.cpp" line="1009" />
      <source>error: %1</source>
      <translation>错误：%1</translation>
    </message>
    <message>
      <source>not started</source>
      <translation>未启动</translation>
    </message>
    <message>
      <source>No such MCP server in the settings: %1</source>
      <translation>设置中没有该 MCP 服务器：%1</translation>
    </message>
    <message>
      <source>MCP server is disabled in the settings: %1</source>
      <translation>MCP 服务器已在设置中禁用：%1</translation>
    </message>
    <message>
      <source>All %1 MCP instances are busy.</source>
      <translation>所有 %1 个 MCP 实例均忙碌。</translation>
    </message>
    <message>
      <source>MCP server failed to start.</source>
      <translation>MCP 服务器启动失败。</translation>
    </message>
    <message>
      <source>This MCP instance belongs to another worker.</source>
      <translation>此 MCP 实例属于另一个工作器。</translation>
    </message>
    <message>
      <source>No such MCP instance: %1</source>
      <translation>没有该 MCP 实例：%1</translation>
    </message>
    <message>
      <source>MCP instances: %1 of %2 used</source>
      <translation>MCP 实例：已使用 %1 / %2</translation>
    </message>
    <message>
      <source>No MCP servers are configured.</source>
      <translation>未配置 MCP 服务器。</translation>
    </message>
    <message>
      <source>Templates:</source>
      <translation>模板：</translation>
    </message>
    <message>
      <source>  %1 (%2, %3)</source>
      <translation>  %1 (%2, %3)</translation>
    </message>
    <message>
      <source>enabled</source>
      <translation>已启用</translation>
    </message>
    <message>
      <source>No instance is open. Open one with mcp_control action=open.</source>
      <translation>没有打开的实例。请使用 mcp_control action=open 打开。</translation>
    </message>
    <message>
      <source>Open instances:</source>
      <translation>打开的实例：</translation>
    </message>
    <message>
      <source>%1 tools</source>
      <translation>%1 个工具</translation>
    </message>
    <message>
      <source>starting…</source>
      <translation>启动中…</translation>
    </message>
    <message>
      <source>  %1: %2, owner %3, %4</source>
      <translation>  %1: %2，所有者 %3，%4</translation>
    </message>
    <message>
      <source>The MCP server "%1" is not open. Call mcp_control with action=open and server=%1 first.</source>
      <translation>MCP 服务器 "%1" 未打开。请先调用 mcp_control（action=open，server=%1）。</translation>
    </message>
  </context>
  <context>
    <name>OpenAiCompatibleClient</name>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="430" />
      <source>The client is busy with a previous request.</source>
      <translation>客户端正忙（上一个请求）。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="440" />
      <source>Qt was built without SSL. Put the OpenSSL libraries next to the program.</source>
      <translation>Qt 未启用 SSL。请将 OpenSSL 库放在程序旁。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="545" />
      <source>No API key set in the profile "%1".</source>
      <translation>配置「%1」中未设置 API 密钥。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="555" />
      <source>HTTP 401: invalid API key.</source>
      <translation>HTTP 401：API 密钥无效。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="557" />
      <source>HTTP 413: request too large.</source>
      <translation>HTTP 413：请求过大。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="559" />
      <source>HTTP 429: too many requests, wait and retry.</source>
      <translation>HTTP 429：请求过于频繁，请稍后重试。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="565" />
      <source>HTTP %1: the server is temporarily unavailable. %2</source>
      <translation>HTTP %1：服务器暂时不可用。%2</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="566" />
      <source>HTTP %1: the server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1：服务器暂时不可用，请稍后重试。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="569" />
      <source>HTTP %1: %2</source>
      <translation>HTTP %1：%2</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="570" />
      <source>HTTP %1</source>
      <translation>HTTP %1</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="658" />
      <source>Request canceled.</source>
      <translation>请求已取消。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="660" />
      <source>The model did not respond within %1 s — request aborted by timeout. Retry the request or increase the timeout in the settings.</source>
      <translation>模型在 %1 秒内没有回答 — 请求因超时中断。请重试，或在设置中增大超时。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="664" />
      <source>network error: %1</source>
      <translation>网络错误：%1</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="861" />
      <source>Network error: empty response.</source>
      <translation>网络错误：空响应。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="1116" />
      <source>Invalid JSON: %1</source>
      <translation>JSON 无效：%1</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="1122" />
      <source>The API response is not a JSON object.</source>
      <translation>API 响应不是 JSON 对象。</translation>
    </message>
    <message>
      <location filename="../src/openaicompatibleclient.cpp" line="1142" />
      <source>The response has no choices.</source>
      <translation>响应中没有 choices。</translation>
    </message>
    <message>
      <source>Network error: %1</source>
      <translation>网络错误：%1</translation>
    </message>
    <message>
      <source>The local model server is not available.</source>
      <translation>本地模型服务器不可用。</translation>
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
      <translation>项目</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="649" />
      <location filename="../src/projecttreedock.cpp" line="777" />
      <source>No project open</source>
      <translation>未打开项目</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="755" />
      <location filename="../src/projecttreedock.cpp" line="780" />
      <source>Project — %1</source>
      <translation>项目 — %1</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1209" />
      <location filename="../src/projecttreedock.cpp" line="1349" />
      <location filename="../src/projecttreedock.cpp" line="1364" />
      <source>Copying</source>
      <translation>复制</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1210" />
      <source>«%1» already exists. Replace it?</source>
      <translation>“%1”已存在。替换？</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1211" />
      <source>Replace</source>
      <translation>替换</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1212" />
      <source>Replace all</source>
      <translation>全部替换</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1213" />
      <source>Skip</source>
      <translation>跳过</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1214" />
      <location filename="../src/projecttreedock.cpp" line="1474" />
      <source>Cancel</source>
      <translation>取消</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1244" />
      <location filename="../src/projecttreedock.cpp" line="1269" />
      <location filename="../src/projecttreedock.cpp" line="1276" />
      <location filename="../src/projecttreedock.cpp" line="1300" />
      <location filename="../src/projecttreedock.cpp" line="1307" />
      <location filename="../src/projecttreedock.cpp" line="1314" />
      <source>Could not copy: %1</source>
      <translation>无法复制：%1</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1254" />
      <source>Cannot copy a directory into itself.</source>
      <translation>不能把文件夹复制到自身内部。</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1350" />
      <source>Cannot copy here.</source>
      <translation>不能复制到这里。</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1381" />
      <source>Open</source>
      <translation>打开</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1386" />
      <source>Show in Explorer</source>
      <translation>在文件管理器中显示</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1389" />
      <source>Copy path</source>
      <translation>复制路径</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1397" />
      <location filename="../src/projecttreedock.cpp" line="1473" />
      <source>Delete</source>
      <translation>删除</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1452" />
      <location filename="../src/projecttreedock.cpp" line="1471" />
      <location filename="../src/projecttreedock.cpp" line="1490" />
      <source>Deleting</source>
      <translation>删除</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1453" />
      <source>Cannot delete the project root.</source>
      <translation>不能删除项目根目录。</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1462" />
      <source>Delete the directory «%1» and all of its contents?</source>
      <translation>删除文件夹“%1”及其全部内容？</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1464" />
      <source>Delete «%1»?</source>
      <translation>删除“%1”？</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1467" />
      <source>Delete the selection (%1)?</source>
      <translation>删除所选（%1）？</translation>
    </message>
    <message>
      <location filename="../src/projecttreedock.cpp" line="1491" />
      <source>Could not delete: %1</source>
      <translation>无法删除：%1</translation>
    </message>
  </context>
  <context>
    <name>QObject</name>
    <message>
      <source>supports thinking level</source>
      <translation>支持思考级别</translation>
    </message>
    <message>
      <source>supports thinking level=%1</source>
      <translation>支持思考级别=%1</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2396" />
      <source>delegate</source>
      <translation>交给子工作者</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2398" />
      <location filename="../src/settingstools.cpp" line="846" />
      <source>Tool</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2399" />
      <source>self</source>
      <translation>自己做</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2418" />
      <source>Action plan</source>
      <translation>行动计划</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2427" />
      <source>Steps</source>
      <translation>步骤</translation>
    </message>
    <message>
      <location filename="../src/conversationwidget.cpp" line="2446" />
      <source>Why: %1</source>
      <translation>原因：%1</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2977" />
      <source>%1 h %2 min %3 s</source>
      <translation>%1 小时 %2 分钟 %3 秒</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2979" />
      <source>%1 min %2 s</source>
      <translation>%1 分 %2 秒</translation>
    </message>
    <message>
      <location filename="../src/mainwindow.cpp" line="2980" />
      <source>%1 s</source>
      <translation>%1 秒</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="249" />
      <source>Insert your resource and deployment name.</source>
      <translation>请替换为自己的 resource 和 deployment 名称。</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="256" />
      <source>Insert ACCOUNT_ID.</source>
      <translation>请替换 ACCOUNT_ID。</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="360" />
      <source>Check the provider's /audio/generations endpoint.</source>
      <translation>请核对提供商的 /audio/generations 端点。</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="366" />
      <source>Depends on the provider's support on OpenRouter.</source>
      <translation>取决于该提供商在 OpenRouter 上是否支持。</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="374" />
      <source>Often an async job; the response may be an id/status.</source>
      <translation>通常是异步任务；响应可能是 id/status。</translation>
    </message>
    <message>
      <location filename="../src/modelprofilepresets.cpp" line="380" />
      <source>Check the model id in the OpenRouter catalog.</source>
      <translation>请在 OpenRouter 目录中确认 model id。</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="304" />
      <location filename="../src/projectfiletools.cpp" line="1232" />
      <source>Create file outside the project:
%1</source>
      <translation>在项目外创建文件：
%1</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="457" />
      <location filename="../src/projectfiletools.cpp" line="637" />
      <source>Modify file outside the project:
%1</source>
      <translation>在项目外修改文件：
%1</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="1109" />
      <source>Delete file outside the project:
%1</source>
      <translation>在项目外删除文件：
%1</translation>
    </message>
    <message>
      <location filename="../src/projectfiletools.cpp" line="1228" />
      <source>Rename or move outside the project:
%1
→ %2</source>
      <translation>在项目外重命名或移动：
%1
→ %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="70" />
      <source>project settings</source>
      <translation>项目设置</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="71" />
      <source>program settings</source>
      <translation>程序设置</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="306" />
      <source>limits and action control</source>
      <translation>限额与操作控制</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="308" />
      <source>model profiles (without API keys)</source>
      <translation>模型配置（不含 API 密钥）</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="310" />
      <source>worker presets</source>
      <translation>工作者预设</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="312" />
      <source>MCP servers</source>
      <translation>MCP 服务器</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="314" />
      <source>all sections (API keys are not revealed)</source>
      <translation>全部栏目（不显示 API 密钥）</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="316" />
      <source>Read %1: %2</source>
      <translation>读取 %1：%2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="319" />
      <location filename="../src/settingstools.cpp" line="1544" />
      <source>
Why: %1</source>
      <translation>
原因：%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="462" />
      <source>name=%1</source>
      <translation>名称=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="464" />
      <source>API address=%1</source>
      <translation>API 地址=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="466" />
      <source>model=%1</source>
      <translation>模型=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="468" />
      <source>task class=%1</source>
      <translation>任务类别=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="470" />
      <source>purpose=%1</source>
      <translation>用途=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="472" />
      <source>balance URL=%1</source>
      <translation>余额 URL=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="474" />
      <source>balance JSON path=%1</source>
      <translation>余额 JSON 路径=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="476" />
      <source>request path=%1</source>
      <translation>请求路径=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="478" />
      <source>task status path=%1</source>
      <translation>任务状态路径=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="480" />
      <source>model catalog=%1</source>
      <translation>模型目录=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="482" />
      <source>extra request fields=%1</source>
      <translation>附加请求字段=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="484" />
      <source>function call limit=%1</source>
      <translation>函数调用上限=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="486" />
      <source>context cap=%1</source>
      <translation>上下文上限=%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="496" />
      <source>name</source>
      <translation>名称</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="498" />
      <source>API address</source>
      <translation>API 地址</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="500" />
      <source>Model</source>
      <translation>模型</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="502" />
      <source>task class</source>
      <translation>任务类别</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="504" />
      <source>purpose</source>
      <translation>用途</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="506" />
      <source>Balance URL</source>
      <translation>余额 URL</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="508" />
      <source>Balance JSON path</source>
      <translation>余额 JSON 路径</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="510" />
      <source>Request path</source>
      <translation>请求路径</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="512" />
      <source>Task status path</source>
      <translation>任务状态路径</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="514" />
      <source>Model catalog</source>
      <translation>模型目录</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="516" />
      <source>Extra request fields</source>
      <translation>附加请求字段</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="518" />
      <source>Function call limit</source>
      <translation>函数调用上限</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="520" />
      <source>Context cap</source>
      <translation>上下文上限</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="562" />
      <source>(empty)</source>
      <translation>(空)</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="579" />
      <location filename="../src/settingstools.cpp" line="962" />
      <location filename="../src/settingstools.cpp" line="1001" />
      <source>%1: %2 → %3</source>
      <translation>%1：%2 → %3</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="749" />
      <source>Add model profile: %1 (API key stays empty)</source>
      <translation>添加模型配置：%1（API 密钥保持为空）</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="779" />
      <source>Change model profile "%1": %2</source>
      <translation>修改模型配置“%1”：%2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="798" />
      <source>Delete model profile "%1" (%2) and presets on it</source>
      <translation>删除模型配置“%1”（%2）以及使用它的预设</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="847" />
      <source>Executor</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="874" />
      <source>Add worker preset: %1</source>
      <translation>添加工作者预设：%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="900" />
      <source>Change worker preset %1 → %2</source>
      <translation>修改工作者预设 %1 → %2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="920" />
      <source>Delete worker preset %1</source>
      <translation>删除工作者预设 %1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1003" />
      <location filename="../src/settingstools.cpp" line="1004" />
      <source>Yes</source>
      <translation>是</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1003" />
      <location filename="../src/settingstools.cpp" line="1004" />
      <source>No</source>
      <translation>否</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1025" />
      <source>Root preset: %1</source>
      <translation>根预设：%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1048" />
      <source>Allow without confirmation commands: %1</source>
      <translation>允许以下命令无需确认：%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1066" />
      <source>Require confirmation again for commands: %1</source>
      <translation>再次要求确认以下命令：%1</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1088" />
      <source>environment set</source>
      <translation>已设置环境变量</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1090" />
      <source>headers set</source>
      <translation>已设置请求头</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1092" />
      <source>disabled</source>
      <translation>已关闭</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1205" />
      <source>Add MCP server "%1": %2</source>
      <translation>添加 MCP 服务器“%1”：%2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1233" />
      <source>Change MCP server "%1": %2</source>
      <translation>修改 MCP 服务器“%1”：%2</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1252" />
      <source>Delete MCP server "%1"</source>
      <translation>删除 MCP 服务器“%1”</translation>
    </message>
    <message>
      <location filename="../src/settingstools.cpp" line="1539" />
      <source>Change %1:</source>
      <translation>更改 %1：</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="129" />
      <source>Git not found. Install Git and restart the program.</source>
      <translation>未找到 Git。请安装 Git 后重新启动程序。</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="146" />
      <source>Failed to start Git.</source>
      <translation>无法启动 Git。</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="153" />
      <source>Running Git…</source>
      <translation>正在执行 Git…</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="154" />
      <source>Cancel</source>
      <translation>取消</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="155" />
      <source>Version control</source>
      <translation>版本控制</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="202" />
      <source>Canceled.</source>
      <translation>已取消。</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="209" />
      <source>The Git command did not finish in time.</source>
      <translation>Git 命令未在时限内完成。</translation>
    </message>
    <message>
      <location filename="../src/vcsrepo.cpp" line="235" />
      <source>The Git command finished with an error.</source>
      <translation>Git 命令执行失败。</translation>
    </message>
    <message>
      <source>balance JSON path</source>
      <translation>余额 JSON 路径</translation>
    </message>
    <message>
      <source>balance URL</source>
      <translation>余额 URL</translation>
    </message>
    <message>
      <source>context cap</source>
      <translation>上下文上限</translation>
    </message>
    <message>
      <source>executor</source>
      <translation>执行器</translation>
    </message>
    <message>
      <source>extra request fields</source>
      <translation>额外请求字段</translation>
    </message>
    <message>
      <source>function call limit</source>
      <translation>函数调用上限</translation>
    </message>
    <message>
      <source>model</source>
      <translation>模型</translation>
    </message>
    <message>
      <source>model catalog</source>
      <translation>模型目录</translation>
    </message>
    <message>
      <source>no</source>
      <translation>否</translation>
    </message>
    <message>
      <source>request path</source>
      <translation>请求路径</translation>
    </message>
    <message>
      <source>task status path</source>
      <translation>任务状态路径</translation>
    </message>
    <message>
      <source>tool</source>
      <translation>工具</translation>
    </message>
    <message>
      <source>yes</source>
      <translation>是</translation>
    </message>
    <message>
      <source>local model=%1</source>
      <translation>本地模型=%1</translation>
    </message>
  </context>
  <context>
    <name>QwenCloudClient</name>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="53" />
      <source>No Qwen Cloud API key set. Create a key: https://www.qwencloud.com/</source>
      <translation>未设置 Qwen Cloud API 密钥。创建密钥：https://www.qwencloud.com/</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="62" />
      <source>HTTP 401: Qwen Cloud key rejected. Check the key at https://www.qwencloud.com/</source>
      <translation>HTTP 401：Qwen Cloud 密钥被拒绝。请在 https://www.qwencloud.com/ 检查密钥</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="66" />
      <source>HTTP 402: no funds on the Qwen Cloud account or the quota is exhausted.</source>
      <translation>HTTP 402：Qwen Cloud 余额不足或配额已用尽。</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="70" />
      <source>HTTP 429: Qwen Cloud limit reached, wait and retry.</source>
      <translation>HTTP 429：Qwen Cloud 限额已用尽，请稍后重试。</translation>
    </message>
    <message>
      <location filename="../src/qwencloudclient.cpp" line="74" />
      <source>HTTP %1: the Qwen Cloud server is temporarily unavailable, retry later.</source>
      <translation>HTTP %1：Qwen Cloud 服务器暂时不可用，请稍后重试。</translation>
    </message>
  </context>
  <context>
    <name>SettingsPage</name>
    <message>
      <source>Supports thinking level</source>
      <translation>支持思考级别</translation>
    </message>
    <message>
      <source>The profile's API accepts a thinking depth (reasoning_effort / enable_thinking / thinking). Known providers are detected automatically; tick this for a custom gateway.</source>
      <translation>该配置的 API 接受思考深度（reasoning_effort / enable_thinking / thinking）。已知提供商会自动识别；自定义网关请勾选此项。</translation>
    </message>
    <message>
      <source>Request autocomplete</source>
      <translation>请求自动补全</translation>
    </message>
    <message>
      <source>Model profile</source>
      <translation>模型配置文件</translation>
    </message>
    <message>
      <source>Hint length</source>
      <translation>提示长度</translation>
    </message>
    <message>
      <source> tokens</source>
      <translation> 令牌</translation>
    </message>
    <message>
      <source>Delay after typing</source>
      <translation>输入后延迟</translation>
    </message>
    <message>
      <source>Conversation context size</source>
      <translation>预置上下文大小（字符）</translation>
    </message>
    <message>
      <source> chars</source>
      <translation> 字符</translation>
    </message>
    <message>
      <source>How many last characters of the main worker conversation are sent to the model before the instruction, so the hint follows the talk. The fragment is cut at a message or word boundary. 0 — do not send any.</source>
      <translation>发送给模型的主工作器对话末尾字符数，放在指令之前，使提示延续当前对话。片段按消息或单词边界截断。0 — 不发送。</translation>
    </message>
    <message>
      <source> ms</source>
      <translation> 毫秒</translation>
    </message>
    <message>
      <source>Disabled</source>
      <translation>已禁用</translation>
    </message>
    <message>
      <source>Local models</source>
      <translation>本地模型</translation>
    </message>
    <message>
      <source>The model catalog config/models.ini is missing or empty.</source>
      <translation>模型目录 config/models.ini 缺失或为空。</translation>
    </message>
    <message>
      <source>Download</source>
      <translation>下载</translation>
    </message>
    <message>
      <source>Delete</source>
      <translation>删除</translation>
    </message>
    <message>
      <source>License</source>
      <translation>许可证</translation>
    </message>
    <message>
      <source>Downloading %1 %</source>
      <translation>正在下载 %1 %</translation>
    </message>
    <message>
      <source>Downloaded</source>
      <translation>已下载</translation>
    </message>
    <message>
      <source>Not downloaded</source>
      <translation>未下载</translation>
    </message>
    <message>
      <source>Profile %1</source>
      <translation>配置文件 %1</translation>
    </message>
    <message>
      <source>Local model on this computer</source>
      <translation>本机本地模型</translation>
    </message>
    <message>
      <source>Delete model</source>
      <translation>删除模型</translation>
    </message>
    <message>
      <source>Remove the downloaded weights of %1? The profile local-%2 stays.</source>
      <translation>删除已下载的 %1 权重？配置文件 local-%2 会保留。</translation>
    </message>
    <message>
      <source>The download of %1 failed: %2</source>
      <translation>下载 %1 失败：%2</translation>
    </message>
    <message>
      <source>%1 - %2 (port %3)</source>
      <translation>%1 - %2 (端口 %3)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="231" />
      <location filename="../src/settingspage.cpp" line="418" />
      <source>Display</source>
      <translation>显示</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="233" />
      <location filename="../src/settingspage.cpp" line="435" />
      <source>Show forwarded context between workers</source>
      <translation>显示工作者之间转发的上下文</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="235" />
      <location filename="../src/settingspage.cpp" line="437" />
      <source>Child worker reports and other forwarded context in worker chats and in the log. Does not affect model history.</source>
      <translation>子工作者报告及其他转发上下文显示在工作者聊天和日志中。不影响模型历史。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="237" />
      <location filename="../src/settingspage.cpp" line="442" />
      <source>View requests and responses</source>
      <translation>查看请求与响应</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="238" />
      <location filename="../src/settingspage.cpp" line="444" />
      <source>Every text request and every model response is shown in a modal window. While the window is open, no data is sent to the model.</source>
      <translation>每个文本请求和每个模型响应显示在模态窗口中。窗口打开时不向模型发送数据。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="248" />
      <location filename="../src/settingspage.cpp" line="420" />
      <source>Context</source>
      <translation>上下文</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="250" />
      <location filename="../src/settingspage.cpp" line="423" />
      <source>Drop large files from context</source>
      <translation>从上下文中删除大文件</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="252" />
      <location filename="../src/settingspage.cpp" line="425" />
      <source>The file body is dropped only when the model asks for FILE_DROP and it is not below the threshold. Small files stay.</source>
      <translation>只有当模型用 FILE_DROP 要求删除，且正文不小于阈值时，才会移除。较小的文件会保留。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="256" />
      <location filename="../src/settingspage.cpp" line="429" />
      <source> KB</source>
      <translation> KB</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="258" />
      <source>File body size in context. Smaller fragments are not dropped.</source>
      <translation>上下文中文件正文的大小。更小的片段会保留。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="261" />
      <location filename="../src/settingspage.cpp" line="431" />
      <source>Size threshold:</source>
      <translation>大小阈值：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="356" />
      <location filename="../src/settingspage.cpp" line="398" />
      <source>Language</source>
      <translation>语言</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="373" />
      <location filename="../src/settingspage.cpp" line="400" />
      <source>Interface language</source>
      <translation>界面语言</translation>
    </message>
    <message>
      <source>Model language</source>
      <translation>模型语言</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="450" />
      <location filename="../src/settingspage.cpp" line="881" />
      <source>Model profiles</source>
      <translation>模型配置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="452" />
      <location filename="../src/settingspage.cpp" line="1969" />
      <source>profile name</source>
      <translation>配置名称</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="454" />
      <location filename="../src/settingspage.cpp" line="1973" />
      <source>model id</source>
      <translation>模型标识符</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="456" />
      <location filename="../src/settingspage.cpp" line="1976" />
      <source>API token</source>
      <translation>API 令牌</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="459" />
      <location filename="../src/settingspage.cpp" line="1993" />
      <source>empty = auto; DeepSeek /user/balance, Qwen /api/v1/quotas</source>
      <translation>空 = 自动；DeepSeek /user/balance，Qwen /api/v1/quotas</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="462" />
      <location filename="../src/settingspage.cpp" line="1996" />
      <source>opt. JSON path: data.credits or balance_infos.0.total_balance</source>
      <translation>可选 JSON 路径：data.credits 或 balance_infos.0.total_balance</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="464" />
      <location filename="../src/settingspage.cpp" line="527" />
      <location filename="../src/settingspage.cpp" line="714" />
      <location filename="../src/settingspage.cpp" line="896" />
      <location filename="../src/settingspage.cpp" line="956" />
      <location filename="../src/settingspage.cpp" line="2849" />
      <source>Add</source>
      <translation>添加</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="466" />
      <location filename="../src/settingspage.cpp" line="529" />
      <location filename="../src/settingspage.cpp" line="897" />
      <location filename="../src/settingspage.cpp" line="957" />
      <source>Copy</source>
      <translation>复制</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="468" />
      <location filename="../src/settingspage.cpp" line="531" />
      <location filename="../src/settingspage.cpp" line="716" />
      <location filename="../src/settingspage.cpp" line="898" />
      <location filename="../src/settingspage.cpp" line="958" />
      <location filename="../src/settingspage.cpp" line="2850" />
      <source>Edit</source>
      <translation>编辑</translation>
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
      <translation>删除</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="473" />
      <location filename="../src/settingspage.cpp" line="2157" />
      <source>Profile name:</source>
      <translation>配置名称：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="474" />
      <location filename="../src/settingspage.cpp" line="2158" />
      <source>API address:</source>
      <translation>API 地址：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="475" />
      <location filename="../src/settingspage.cpp" line="2159" />
      <source>Model:</source>
      <translation>模型：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="476" />
      <location filename="../src/settingspage.cpp" line="2160" />
      <source>Token:</source>
      <translation>令牌：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="477" />
      <location filename="../src/settingspage.cpp" line="2161" />
      <source>API task class:</source>
      <translation>API 任务类别：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="478" />
      <location filename="../src/settingspage.cpp" line="2162" />
      <source>Model purpose:</source>
      <translation>模型用途：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="479" />
      <location filename="../src/settingspage.cpp" line="2163" />
      <source>Balance URL:</source>
      <translation>余额 URL：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="480" />
      <location filename="../src/settingspage.cpp" line="2164" />
      <source>Balance JSON path:</source>
      <translation>JSON 余额路径：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="484" />
      <location filename="../src/settingspage.cpp" line="1990" />
      <source>briefly: what task this model is for, e.g. image generation / segmentation</source>
      <translation>简要说明该模型的用途，例如图像生成 / 分割</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="495" />
      <location filename="../src/settingspage.cpp" line="1634" />
      <location filename="../src/settingspage.cpp" line="1980" />
      <source>Image generation</source>
      <translation>图像生成</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="498" />
      <location filename="../src/settingspage.cpp" line="1636" />
      <location filename="../src/settingspage.cpp" line="1981" />
      <source>Speech (TTS/STT)</source>
      <translation>语音 (TTS/STT)</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="501" />
      <location filename="../src/settingspage.cpp" line="1638" />
      <location filename="../src/settingspage.cpp" line="1982" />
      <source>Audio generation</source>
      <translation>音频生成</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="504" />
      <location filename="../src/settingspage.cpp" line="1640" />
      <location filename="../src/settingspage.cpp" line="1983" />
      <source>Video generation</source>
      <translation>视频生成</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="507" />
      <location filename="../src/settingspage.cpp" line="1387" />
      <location filename="../src/settingspage.cpp" line="1642" />
      <location filename="../src/settingspage.cpp" line="1984" />
      <source>Embeddings</source>
      <translation>嵌入</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="510" />
      <location filename="../src/settingspage.cpp" line="1092" />
      <location filename="../src/settingspage.cpp" line="1388" />
      <location filename="../src/settingspage.cpp" line="1644" />
      <location filename="../src/settingspage.cpp" line="1985" />
      <source>Decisions</source>
      <translation>决策（Decisions）</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="513" />
      <location filename="../src/settingspage.cpp" line="1095" />
      <location filename="../src/settingspage.cpp" line="1389" />
      <location filename="../src/settingspage.cpp" line="1646" />
      <location filename="../src/settingspage.cpp" line="1986" />
      <source>Other</source>
      <translation>其他</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="517" />
      <location filename="../src/settingspage.cpp" line="1649" />
      <location filename="../src/settingspage.cpp" line="1979" />
      <source>LLM (text / agent)</source>
      <translation>LLM（文本 / 智能体）</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="525" />
      <location filename="../src/settingspage.cpp" line="939" />
      <location filename="../src/settingspage.cpp" line="1224" />
      <location filename="../src/settingspage.cpp" line="2495" />
      <location filename="../src/settingspage.cpp" line="2508" />
      <source>Workers</source>
      <translation>工作单元</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="536" />
      <location filename="../src/settingspage.cpp" line="2448" />
      <source>Worker type:</source>
      <translation>工作者类型：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="537" />
      <location filename="../src/settingspage.cpp" line="2449" />
      <source>Model profile:</source>
      <translation>模型配置：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="549" />
      <location filename="../src/settingspage.cpp" line="1060" />
      <location filename="../src/settingspage.cpp" line="1618" />
      <location filename="../src/settingspage.cpp" line="2244" />
      <source>Tool</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="555" />
      <location filename="../src/settingspage.cpp" line="1066" />
      <location filename="../src/settingspage.cpp" line="1623" />
      <location filename="../src/settingspage.cpp" line="2243" />
      <source>Executor</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="564" />
      <location filename="../src/settingspage.cpp" line="996" />
      <source>Root executor preset when creating a project and clearing a session. Only an executor preset can be selected.</source>
      <translation>创建项目和清空会话时使用的根执行者预设。只能选择执行者预设。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="568" />
      <location filename="../src/settingspage.cpp" line="1001" />
      <source>Root executor preset:</source>
      <translation>根执行者预设：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="571" />
      <location filename="../src/settingspage.cpp" line="1012" />
      <source>The main chat is level 0. At maximum depth the executor no longer creates children.</source>
      <translation>主聊天是第 0 层。达到最大深度后，执行者不再创建子级。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="574" />
      <location filename="../src/settingspage.cpp" line="1018" />
      <source>How many workers call the model at the same time. The rest wait in a queue and start when a slot frees up.</source>
      <translation>可同时调用模型的工作者数量。其余在队列中等待，有空位时启动。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="579" />
      <location filename="../src/settingspage.cpp" line="1027" />
      <source> s</source>
      <translation> 秒</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="580" />
      <location filename="../src/settingspage.cpp" line="1028" />
      <source>How long to wait for a model answer to one request. If the server stays silent longer, the request is aborted with a timeout error instead of hanging forever.</source>
      <translation>单次模型响应的等待时间。超时则中断并报错，而不是无限挂起。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="586" />
      <location filename="../src/settingspage.cpp" line="1036" />
      <source>Maximum nesting depth:</source>
      <translation>最大嵌套深度：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="588" />
      <location filename="../src/settingspage.cpp" line="1037" />
      <source>Workers running at once:</source>
      <translation>同时运行的工作者：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="589" />
      <location filename="../src/settingspage.cpp" line="1038" />
      <source>Model response timeout:</source>
      <translation>模型回复超时：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="595" />
      <location filename="../src/settingspage.cpp" line="2169" />
      <source>Function call limit:</source>
      <translation>函数调用限额：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="596" />
      <location filename="../src/settingspage.cpp" line="2175" />
      <source>Context cap:</source>
      <translation>上下文上限：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="600" />
      <source>Maximum function calls per turn (up to 10000). After the limit the worker must finish the task.</source>
      <translation>每轮最多函数调用次数（上限 10000）。达到限制后工作者必须结束任务。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="604" />
      <location filename="../src/settingspage.cpp" line="606" />
      <location filename="../src/settingspage.cpp" line="1679" />
      <location filename="../src/settingspage.cpp" line="2028" />
      <location filename="../src/settingspage.cpp" line="2034" />
      <location filename="../src/settingspage.cpp" line="2046" />
      <source>model window</source>
      <translation>模型窗口</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="609" />
      <location filename="../src/settingspage.cpp" line="2537" />
      <source>Project</source>
      <translation>项目</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="612" />
      <location filename="../src/settingspage.cpp" line="2554" />
      <source>Action control</source>
      <translation>操作控制</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="615" />
      <location filename="../src/settingspage.cpp" line="2557" />
      <source>Command line control</source>
      <translation>命令行控制</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="617" />
      <location filename="../src/settingspage.cpp" line="2559" />
      <source>Ask for confirmation before running commands. The "always" list applies to this settings scope.</source>
      <translation>执行命令前请求确认。「始终允许」列表适用于此设置集。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="623" />
      <location filename="../src/settingspage.cpp" line="2562" />
      <source>Control of files outside the working directory</source>
      <translation>控制工作目录外的文件变更</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="625" />
      <location filename="../src/settingspage.cpp" line="2564" />
      <source>Ask for confirmation when creating, changing, or deleting files outside the project.</source>
      <translation>在项目外创建、修改或删除文件时请求确认。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="630" />
      <location filename="../src/settingspage.cpp" line="2566" />
      <source>Control of system settings changes</source>
      <translation>系统设置变更控制</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="632" />
      <location filename="../src/settingspage.cpp" line="2568" />
      <source>Ask for confirmation for commands touching system settings (reg, netsh, sc, etc.), even if command line control is off.</source>
      <translation>对影响系统设置的命令（reg、netsh、sc 等）请求确认，即使命令行控制已关闭。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="636" />
      <location filename="../src/settingspage.cpp" line="2580" />
      <source>Granted "always" permissions:</source>
      <translation>已授予的“始终”许可：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="638" />
      <location filename="../src/settingspage.cpp" line="2577" />
      <source>Revoke permission</source>
      <translation>撤销许可</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="641" />
      <location filename="../src/settingspage.cpp" line="2679" />
      <source>Appearance</source>
      <translation>外观</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="643" />
      <location filename="../src/settingspage.cpp" line="2699" />
      <source>Apply appearance</source>
      <translation>应用外观</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="646" />
      <location filename="../src/settingspage.cpp" line="2731" />
      <source>Font size:</source>
      <translation>字体大小：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="647" />
      <source>Text color:</source>
      <translation>文字颜色：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="648" />
      <source>Background color:</source>
      <translation>背景色：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="649" />
      <source>Panel color:</source>
      <translation>面板颜色：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="650" />
      <source>Accent color:</source>
      <translation>强调色：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="652" />
      <source>Chat: user messages:</source>
      <translation>聊天：用户消息：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="654" />
      <source>Chat: assistant messages:</source>
      <translation>聊天：助手消息：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="656" />
      <source>Chat: other messages:</source>
      <translation>聊天：其他消息：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="712" />
      <location filename="../src/settingspage.cpp" line="2843" />
      <source>MCP servers</source>
      <translation>MCP 服务器</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="720" />
      <location filename="../src/settingspage.cpp" line="2852" />
      <source>Refresh</source>
      <translation>刷新</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="724" />
      <location filename="../src/settingspage.cpp" line="2845" />
      <source>Connects external tools via the MCP protocol: a local program (stdio) or an HTTP address.</source>
      <translation>通过 MCP 连接外部工具：本地程序（stdio）或 HTTP 地址。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="779" />
      <source>No project is open. Open or create one via the "File" menu.</source>
      <translation>未打开项目。请通过「文件」菜单打开或创建。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="846" />
      <source>Model keys</source>
      <translation>模型密钥</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="847" />
      <source>This computer could not decrypt keys: %1. They were saved on another machine or by another build of the program. Enter the keys again in the model profiles.</source>
      <translation>此计算机无法解密密钥：%1。它们是在另一台机器或其他版本的程序中保存的。请在模型配置文件中重新输入。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="894" />
      <location filename="../src/settingspage.cpp" line="954" />
      <source>Read-only. To edit, double-click or use "Edit".</source>
      <translation>只读。双击或点“编辑”即可修改。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="902" />
      <source>A new profile with the address, model, token, and other parameters of the selected one.</source>
      <translation>用所选配置的地址、模型、令牌和其他参数新建一个配置。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="962" />
      <source>A new worker with the type and model profile of the selected one.</source>
      <translation>用所选工作者的类型和模型配置新建一个工作者。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1077" />
      <source>image</source>
      <translation>图片</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1080" />
      <location filename="../src/settingspage.cpp" line="1384" />
      <source>Speech</source>
      <translation>语音</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1083" />
      <location filename="../src/settingspage.cpp" line="1385" />
      <source>Audio</source>
      <translation>音频</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1086" />
      <location filename="../src/settingspage.cpp" line="1386" />
      <source>Video</source>
      <translation>视频</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1089" />
      <source>Embedding</source>
      <translation>嵌入</translation>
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
      <translation>未选择配置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1225" />
      <source>First add at least one model profile in the program settings.</source>
      <translation>请先在程序设置中添加至少一个模型配置。</translation>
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
      <translation>确定</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1285" />
      <source>Delete worker "%1"?</source>
      <translation>删除工作者“%1”？</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1287" />
      <source>Delete selected workers (%1)?

%2</source>
      <translation>删除选中的工作器（%1）？

%2</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1290" />
      <source>Delete workers</source>
      <translation>删除工作者</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1293" />
      <location filename="../src/settingspage.cpp" line="1558" />
      <source>Yes</source>
      <translation>是</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1294" />
      <location filename="../src/settingspage.cpp" line="1559" />
      <source>No</source>
      <translation>否</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1325" />
      <location filename="../src/settingspage.cpp" line="1329" />
      <location filename="../src/settingspage.cpp" line="1486" />
      <location filename="../src/settingspage.cpp" line="1965" />
      <source>New profile</source>
      <translation>新建配置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1352" />
      <location filename="../src/settingspage.cpp" line="2149" />
      <source>Profile</source>
      <translation>配置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1354" />
      <location filename="../src/settingspage.cpp" line="2151" />
      <source> (copy)</source>
      <translation> （副本）</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1377" />
      <source>Model presets</source>
      <translation>模型预设</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1381" />
      <source>All classes</source>
      <translation>所有类型</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1383" />
      <source>Images</source>
      <translation>图像</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1405" />
      <source>Empty profile (manual)</source>
      <translation>空配置（手动）</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1444" />
      <source>Provider: %1
Class: %2
URL: %3
Model: %4</source>
      <translation>提供方：%1
类别：%2
URL：%3
模型：%4</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1450" />
      <source>
Balance: %1</source>
      <translation>
余额：%1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1452" />
      <source>
Purpose: %1</source>
      <translation>
用途：%1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1467" />
      <location filename="../src/settingspage.cpp" line="2182" />
      <location filename="../src/settingspage.cpp" line="2459" />
      <location filename="../src/settingspage.cpp" line="2972" />
      <location filename="../src/settingspage.cpp" line="3062" />
      <source>Cancel</source>
      <translation>取消</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1537" />
      <source>Delete profile "%1"?</source>
      <translation>删除配置“%1”？</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1539" />
      <source>Delete selected profiles (%1)?

%2</source>
      <translation>删除选中的配置（%1）？

%2</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1544" />
      <source>

Live workers of the current project with these models will be removed. Worker presets that reference these profiles are kept and marked with a missing profile until you choose another one.</source>
      <translation>

当前项目中使用这些模型的运行中工作器将被删除。引用这些配置的工作器预设会保留并标记为缺少配置，直到您选择另一个配置。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1550" />
      <source>

Live workers: %1.</source>
      <translation>

运行中的工作器：%1。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1553" />
      <source>

The last profile cannot be deleted.</source>
      <translation>

最后一个配置无法删除。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1555" />
      <source>Delete model profile</source>
      <translation>删除模型配置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1676" />
      <source>empty</source>
      <translation>空</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1676" />
      <source>set</source>
      <translation>已设置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1683" />
      <source>no model set</source>
      <translation>未指定模型</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1689" />
      <source>%1 tokens (from API /models)</source>
      <translation>%1 令牌（来自 API /models）</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1690" />
      <source>%1 tokens (estimate: API does not report the window size)</source>
      <translation>%1 令牌（估计：API 未返回窗口大小）</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1695" />
      <source>API address</source>
      <translation>API 地址</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1696" />
      <source>Model</source>
      <translation>模型</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1697" />
      <source>Token</source>
      <translation>令牌</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1698" />
      <location filename="../src/settingspage.cpp" line="1741" />
      <source>API task class</source>
      <translation>API 任务类别</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1699" />
      <source>Model purpose</source>
      <translation>模型用途</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1700" />
      <source>Balance URL</source>
      <translation>余额 URL</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1701" />
      <source>Balance JSON path</source>
      <translation>余额 JSON 路径</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1703" />
      <source>Request path</source>
      <translation>请求路径</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1705" />
      <source>Task status path</source>
      <translation>任务状态路径</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1707" />
      <source>Model catalog</source>
      <translation>模型目录</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1709" />
      <location filename="../src/settingspage.cpp" line="2192" />
      <source>Extra request fields</source>
      <translation>附加请求字段</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1710" />
      <source>Function call limit</source>
      <translation>函数调用上限</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1712" />
      <source>Context cap</source>
      <translation>上下文上限</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1713" />
      <source>Window %1</source>
      <translation>窗口 %1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1739" />
      <source>Worker type</source>
      <translation>工作者类型</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1740" />
      <location filename="../src/settingspage.cpp" line="1965" />
      <source>Model profile</source>
      <translation>模型配置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1745" />
      <location filename="../src/settingspage.cpp" line="2260" />
      <source>Specialization</source>
      <translation>专长</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1746" />
      <source>not set</source>
      <translation>未设置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1748" />
      <source>%1 from the list</source>
      <translation>列表中的 %1 个</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1749" />
      <source>all built-in</source>
      <translation>全部内置</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1750" />
      <source>Tools</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1794" />
      <location filename="../src/settingspage.cpp" line="1812" />
      <source>No profiles selected.</source>
      <translation>未选择配置。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="1830" />
      <location filename="../src/settingspage.cpp" line="1848" />
      <source>No workers selected.</source>
      <translation>未选择工作者。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2000" />
      <source>empty = standard path of the task class; otherwise a path from the API address or a full URL</source>
      <translation>留空 = 该任务类别的标准路径；否则为相对 API 地址的路径，或完整 URL</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2002" />
      <source>Where to send the generation request. Needed when the provider has a non-standard path.</source>
      <translation>生成请求的发送地址。提供商路径不标准时需要填写。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2005" />
      <source>empty = link from the response or /tasks/{id}; template with {id}</source>
      <translation>留空 = 响应中的链接或 /tasks/{id}；含 {id} 的模板</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2007" />
      <source>Polling an async task. {id} is replaced with the id from the response.</source>
      <translation>轮询异步任务。{id} 会替换为响应中的标识。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2010" />
      <source>empty = /models; catalog with the model parameter schema</source>
      <translation>留空 = /models；带模型参数结构的目录</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2012" />
      <source>Where to get allowed model parameters and their values for workers.</source>
      <translation>工作者从这里读取模型允许的参数及其取值。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2015" />
      <source>JSON object added to every generation request: {"key": value}</source>
      <translation>加入每个生成请求的 JSON 对象：{"key": value}</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2017" />
      <source>Constant request fields for this model. Fields from the worker task take priority.</source>
      <translation>此模型的固定请求字段。工作者任务中的字段优先。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2031" />
      <location filename="../src/settingspage.cpp" line="2048" />
      <source>0 — full model window. You can set an exact number, including one equal to the window. Otherwise history is compressed earlier, at this cap.</source>
      <translation>0 表示使用模型的完整窗口。也可以填写确切数字，包括与窗口相同的值。否则历史会按此上限提前压缩。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2035" />
      <source>Use the window size obtained from API /models.</source>
      <translation>使用 API /models 返回的窗口大小。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2058" />
      <source>The API did not report the window size. Set the context cap as a number.</source>
      <translation>API 未返回窗口大小。请用数字填写上下文上限。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2107" />
      <source>From preset…</source>
      <translation>从预设…</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2128" />
      <location filename="../src/settingspage.cpp" line="2418" />
      <source>Do not copy</source>
      <translation>不复制</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2155" />
      <location filename="../src/settingspage.cpp" line="2446" />
      <source>Based on:</source>
      <translation>基于：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2165" />
      <source>Request path:</source>
      <translation>请求路径：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2166" />
      <source>Task status path:</source>
      <translation>任务状态路径：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2167" />
      <source>Model catalog:</source>
      <translation>模型目录：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2168" />
      <source>Extra request fields:</source>
      <translation>附加请求字段：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2193" />
      <source>A JSON object of the form {"key": value} is required.
%1</source>
      <translation>需要形如 {"key": value} 的 JSON 对象。
%1</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2239" />
      <source>New worker</source>
      <translation>新建工作者</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2239" />
      <source>Worker</source>
      <translation>工作者</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2256" />
      <location filename="../src/settingspage.cpp" line="2439" />
      <source>profile not found</source>
      <translation>未找到配置</translation>
    </message>
    <message>
      <source>profile not found: %1</source>
      <translation>未找到配置：%1</translation>
    </message>
    <message>
      <source>The model profile "%1" was deleted or renamed. The preset is kept; open it and choose another profile.</source>
      <translation>模型配置“%1”已删除或重命名。预设已保留；请打开它并选择另一个配置。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2262" />
      <source>briefly: 3D models, office documents, …</source>
      <translation>简要：三维模型、办公文档……</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2288" />
      <source>Check or uncheck all in this section. The arrow collapses the section.</source>
      <translation>勾选或取消本分区的全部工具。箭头可折叠该分区。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2303" />
      <source>Decisions class only</source>
      <translation>仅 Decisions 类</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2352" />
      <source>Built-in</source>
      <translation>标准</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2730" />
      <source>Theme:</source>
      <translation>主题：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2741" />
      <source>Text color</source>
      <translation>文字颜色</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2751" />
      <source>Background color</source>
      <translation>背景色</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2761" />
      <source>Panel color</source>
      <translation>面板颜色</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2771" />
      <source>Accent color</source>
      <translation>强调色</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2781" />
      <source>User message color</source>
      <translation>用户消息颜色</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2791" />
      <source>Assistant message color</source>
      <translation>助手消息颜色</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2801" />
      <source>Other message color</source>
      <translation>其他消息颜色</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2902" />
      <location filename="../src/settingspage.cpp" line="2979" />
      <location filename="../src/settingspage.cpp" line="2985" />
      <location filename="../src/settingspage.cpp" line="2995" />
      <location filename="../src/settingspage.cpp" line="3058" />
      <source>MCP server</source>
      <translation>MCP 服务器</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2926" />
      <source>Enabled</source>
      <translation>已启用</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2932" />
      <source>Command:</source>
      <translation>命令：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2933" />
      <source>Arguments:</source>
      <translation>参数：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2934" />
      <source>Working directory:</source>
      <translation>工作目录：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2935" />
      <source>Environment variables:</source>
      <translation>环境变量：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2939" />
      <source>Address:</source>
      <translation>地址：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2940" />
      <source>Headers:</source>
      <translation>请求头：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2943" />
      <source>Program and arguments for stdio. On Windows use npx.cmd for npm. Each environment variable is a KEY=value line. HTTP headers are one "Name: value" per line.</source>
      <translation>stdio 的程序和参数。在 Windows 上，npm 请填写 npx.cmd。环境变量每行一个 KEY=值。HTTP 请求头每行一个「名称: 值」。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2959" />
      <source>Name:</source>
      <translation>名称：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2960" />
      <source>Transport:</source>
      <translation>传输：</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2979" />
      <source>Specify a name.</source>
      <translation>请填写名称。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2985" />
      <source>Specify a command.</source>
      <translation>请填写命令。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="2996" />
      <source>Specify an http or https address.</source>
      <translation>请填写 http 或 https 地址。</translation>
    </message>
    <message>
      <location filename="../src/settingspage.cpp" line="3059" />
      <source>Delete MCP server "%1"?</source>
      <translation>删除 MCP 服务器“%1”？</translation>
    </message>
    <message>
      <source>Image</source>
      <translation>图像</translation>
    </message>
    <message>
      <source>Profile name</source>
      <translation>配置名称</translation>
    </message>
    <message>
      <source>Hot keys</source>
      <translation>热键</translation>
    </message>
    <message>
      <source>Reset all</source>
      <translation>全部重置</translation>
    </message>
    <message>
      <source>Not assigned</source>
      <translation>未分配</translation>
    </message>
    <message>
      <source>Change…</source>
      <translation>修改…</translation>
    </message>
    <message>
      <source>Press the combination after the button is clicked.</source>
      <translation>点击按钮后请按组合键。</translation>
    </message>
    <message>
      <source>Reset</source>
      <translation>重置</translation>
    </message>
    <message>
      <source>Default: %1</source>
      <translation>默认：%1</translation>
    </message>
    <message>
      <source>Press the combination…</source>
      <translation>请按组合键…</translation>
    </message>
    <message>
      <source>Esc cancels the input, Delete clears the combination.</source>
      <translation>Esc 取消输入，Delete 清除组合键。</translation>
    </message>
    <message>
      <source>Back to the default combination of the program.</source>
      <translation>恢复程序的默认组合键。</translation>
    </message>
    <message>
      <source>A combination needs Ctrl, Alt or a function key, and it must not be one that the text fields and the terminal use.</source>
      <translation>组合键需要包含 Ctrl、Alt 或功能键，且不能是文本框和终端使用的组合。</translation>
    </message>
    <message>
      <source>The combination %1 is used by the text fields.</source>
      <translation>组合键 %1 已被文本框使用。</translation>
    </message>
    <message>
      <source>The combination %1 is already assigned to “%2”. Change it too?</source>
      <translation>组合键 %1 已分配给“%2”。也要修改它吗？</translation>
    </message>
    <message>
      <source>Yes — “%1” gets the combination and the input goes on with “%2”.</source>
      <translation>是——“%1”获得该组合键，随后继续为“%2”输入。</translation>
    </message>
    <message>
      <source>Local launch</source>
      <translation>本地模型启动方式</translation>
    </message>
    <message>
      <source>Auto (GPU when available)</source>
      <translation>自动（可用时使用 GPU）</translation>
    </message>
    <message>
      <source>Processor only</source>
      <translation>仅处理器</translation>
    </message>
    <message>
      <source>GPU only</source>
      <translation>仅 GPU</translation>
    </message>
    <message>
      <source>Auto uses the GPU build of llama.cpp when a Vulkan video card is found and the model fits into its video memory; otherwise the model runs on the processor. GPU only reports the reason when the GPU cannot be used.</source>
      <translation>自动：找到支持 Vulkan 的显卡且模型能放入其显存时使用 llama.cpp 的 GPU 版本；否则在处理器上运行。仅 GPU：无法使用 GPU 时报告原因。</translation>
    </message>
    <message>
      <source>GPU build: not installed</source>
      <translation>GPU 版本：未安装</translation>
    </message>
    <message>
      <source>GPU: not found</source>
      <translation>GPU：未找到</translation>
    </message>
    <message>
      <source>GPU: ready, video memory %1 MB</source>
      <translation>GPU：就绪，显存 %1 MB</translation>
    </message>
    <message>
      <source>unknown</source>
      <translation>未知</translation>
    </message>
    <message>
      <source>%1

%2

License: %3
%4

Accept the license and download the model?</source>
      <translation>%1

%2

许可证：%3
%4

接受许可证并下载模型？</translation>
    </message>
    <message>
      <source>Blitz project root preset:</source>
      <translation>Blitz 项目主工作器预设：</translation>
    </message>
    <message>
      <source>Executor preset for the main worker of a blitz project. Only an executor preset can be selected; "Same as root preset" keeps the ordinary root executor preset.</source>
      <translation>Blitz 项目主工作器的执行者预设。只能选择执行者预设；“与根预设相同”保留普通根执行者预设。</translation>
    </message>
    <message>
      <source>Same as root preset</source>
      <translation>与根预设相同</translation>
    </message>
    <message>
      <source>preset not found: %1</source>
      <translation>未找到预设：%1</translation>
    </message>
  </context>
  <context>
    <name>ModelStore</name>
    <message>
      <source>The license text of the model %1 is missing (looked in config/licenses).</source>
      <translation>模型 %1 的许可证文本缺失（已在 config/licenses 中查找）。</translation>
    </message>
    <message>
      <source>The model is not downloaded yet.</source>
      <translation>模型尚未下载。</translation>
    </message>
    <message>
      <source>Unknown local model: %1</source>
      <translation>未知的本地模型：%1</translation>
    </message>
    <message>
      <source>The model %1 is already being downloaded.</source>
      <translation>模型 %1 已在下载中。</translation>
    </message>
    <message>
      <source>The model %1 is already downloaded.</source>
      <translation>模型 %1 已下载。</translation>
    </message>
    <message>
      <source>Cannot create the model folder: %1</source>
      <translation>无法创建模型文件夹：%1</translation>
    </message>
    <message>
      <source>the server answered with status %1</source>
      <translation>服务器返回状态 %1</translation>
    </message>
    <message>
      <source>the file is %1 bytes, expected %2</source>
      <translation>文件为 %1 字节，预期 %2</translation>
    </message>
    <message>
      <source>cannot read %1</source>
      <translation>无法读取 %1</translation>
    </message>
    <message>
      <source>cannot hash %1</source>
      <translation>无法计算 %1 的哈希</translation>
    </message>
    <message>
      <source>sha256 mismatch: got %1, expected %2</source>
      <translation>sha256 不匹配：得到 %1，预期 %2</translation>
    </message>
    <message>
      <source>cannot rename %1 to %2</source>
      <translation>无法将 %1 重命名为 %2</translation>
    </message>
    <message>
      <source>The model %1 is still being downloaded.</source>
      <translation>模型 %1 仍在下载中。</translation>
    </message>
    <message>
      <source>The model %1 is not downloaded.</source>
      <translation>模型 %1 未下载。</translation>
    </message>
    <message>
      <source>Cannot remove the model folder: %1</source>
      <translation>无法删除模型文件夹：%1</translation>
    </message>
  </context>
  <context>
    <name>SpeechInput</name>
    <message>
      <location filename="../src/speechinput.cpp" line="300" />
      <location filename="../src/speechinput.cpp" line="409" />
      <location filename="../src/speechinput.cpp" line="818" />
      <source>Speech recognition is unavailable: the local Vosk library is missing.</source>
      <translation>无法进行语音识别：没有本地 Vosk 库。</translation>
    </message>
    <message>
      <location filename="../src/speechinput.cpp" line="390" />
      <location filename="../src/speechinput.cpp" line="403" />
      <location filename="../src/speechinput.cpp" line="822" />
      <source>No recognition model for language %1. Put it in %2.</source>
      <translation>没有语言 %1 的识别模型。请将模型放到 %2。</translation>
    </message>
    <message>
      <location filename="../src/speechinput.cpp" line="566" />
      <location filename="../src/speechinput.cpp" line="735" />
      <location filename="../src/speechinput.cpp" line="750" />
      <location filename="../src/speechinput.cpp" line="782" />
      <source>Microphone not found.</source>
      <translation>未找到麦克风。</translation>
    </message>
    <message>
      <location filename="../src/speechinput.cpp" line="576" />
      <location filename="../src/speechinput.cpp" line="605" />
      <location filename="../src/speechinput.cpp" line="620" />
      <location filename="../src/speechinput.cpp" line="647" />
      <location filename="../src/speechinput.cpp" line="754" />
      <source>Failed to open the microphone.</source>
      <translation>无法打开麦克风。</translation>
    </message>
  </context>
  <context>
    <name>TeamSchemaDialog</name>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="451" />
      <location filename="../src/teamschemaeditor.cpp" line="670" />
      <source>Team schema</source>
      <translation>团队结构</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="465" />
      <location filename="../src/teamschemaeditor.cpp" line="466" />
      <location filename="../src/teamschemaeditor.cpp" line="482" />
      <location filename="../src/teamschemaeditor.cpp" line="698" />
      <location filename="../src/teamschemaeditor.cpp" line="1048" />
      <source>Executor</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="467" />
      <source>Receives the request and does the work itself. Spawns children only when a different context or modality is needed.</source>
      <translation>接收请求并自己完成工作。仅在需要另一段上下文或另一种模态时才调用子级。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="483" />
      <location filename="../src/teamschemaeditor.cpp" line="697" />
      <source>Tool</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="490" />
      <source>Add</source>
      <translation>添加</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="495" />
      <source>From file…</source>
      <translation>从文件…</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="508" />
      <source>What this worker should do</source>
      <translation>此工作者应做什么</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="522" />
      <source>Worker:</source>
      <translation>工作者：</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="523" />
      <source>Purpose:</source>
      <translation>用途：</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="543" />
      <location filename="../src/teamschemaeditor.cpp" line="798" />
      <source>Insert into request</source>
      <translation>插入到请求</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="547" />
      <source>Cancel</source>
      <translation>取消</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="662" />
      <source>Load schema</source>
      <translation>加载结构</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="664" />
      <source>Team schema (*.json);;All files (*.*)</source>
      <translation>团队结构 (*.json);;所有文件 (*.*)</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="671" />
      <source>Could not read the schema from the file.</source>
      <translation>无法从文件读取结构。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="673" />
      <source>OK</source>
      <translation>确定</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="798" />
      <source>Save</source>
      <translation>保存</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1017" />
      <source>No workers in the project settings</source>
      <translation>项目设置中没有工作者</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1023" />
      <source>not in the project settings</source>
      <translation>不在项目设置中</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1028" />
      <source>Choose a worker</source>
      <translation>选择工作者</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1324" />
      <source>root executor</source>
      <translation>根执行者</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1326" />
      <location filename="../src/teamschemaeditor.cpp" line="1415" />
      <location filename="../src/teamschemaeditor.cpp" line="1433" />
      <source>Team schema.</source>
      <translation>团队结构。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1328" />
      <source>Create tools via create_tool. The rest — via delegate_task, the parent is listed below. Pass the specified preset_id to every call.</source>
      <translation>工具用 create_tool 创建。其余用 delegate_task 创建，父级见下方。每次调用都传入给定的 preset_id。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1335" />
      <source>Comment to the root executor: %1</source>
      <translation>给根执行者的说明：%1</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1347" />
      <source>not specified</source>
      <translation>未指定</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1355" />
      <source>Tool «%1». Shared, outside the relation tree. Purpose: %2.</source>
      <translation>工具“%1”。共享，不在关系树中。用途：%2。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1360" />
      <source>Tool «%1» (preset_id=%2). Shared, outside the relation tree. Purpose: %3.</source>
      <translation>工具“%1”（preset_id=%2）。共享，不在关系树中。用途：%3。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1366" />
      <source>%1 «%2». Parent: %3. Purpose: %4.</source>
      <translation>%1“%2”。父级：%3。用途：%4。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1371" />
      <source>%1 «%2» (preset_id=%3). Parent: %4. Purpose: %5.</source>
      <translation>%1“%2”（preset_id=%3）。父级：%4。用途：%5。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1378" />
      <source>The schema is mandatory for every worker, not only the root. Each one follows its own node and does not take another's role. Children already receive the schema: do not paste it as text into delegate_task.</source>
      <translation>该方案对每个工作者都有效，不只是根工作者。每个人遵守自己的节点，不担任别人的角色。子工作者已经会收到该方案：不要把它作为文本写入 delegate_task。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1383" />
      <location filename="../src/teamschemaeditor.cpp" line="1416" />
      <location filename="../src/teamschemaeditor.cpp" line="1434" />
      <source>End of team schema.</source>
      <translation>团队结构结束。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1412" />
      <location filename="../src/teamschemaeditor.cpp" line="1430" />
      <source>Mandatory team schema (do not change).</source>
      <translation>必须遵守的团队结构（不要更改）。</translation>
    </message>
    <message>
      <location filename="../src/teamschemaeditor.cpp" line="1413" />
      <location filename="../src/teamschemaeditor.cpp" line="1431" />
      <source>End of mandatory schema.</source>
      <translation>必须遵守的结构结束。</translation>
    </message>
  </context>
  <context>
    <name>UpdateChecker</name>
    <message>
      <location filename="../src/updatechecker.cpp" line="291" />
      <location filename="../src/updatechecker.cpp" line="433" />
      <source>Failed to install the update.</source>
      <translation>无法安装更新。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="308" />
      <location filename="../src/updatechecker.cpp" line="430" />
      <source>Update canceled.</source>
      <translation>更新已取消。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="401" />
      <location filename="../src/updatechecker.cpp" line="411" />
      <location filename="../src/updatechecker.cpp" line="848" />
      <source>Failed to launch the installer: %1</source>
      <translation>无法启动安装程序：%1</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="523" />
      <source>Checking for updates…</source>
      <translation>正在检查更新…</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="701" />
      <source>Your version is up to date!</source>
      <translation>您的程序已是最新版本！</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="720" />
      <location filename="../src/updatechecker.cpp" line="736" />
      <location filename="../src/updatechecker.cpp" line="865" />
      <location filename="../src/updatechecker.cpp" line="926" />
      <source>Update check failed.</source>
      <translation>检查更新失败。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="744" />
      <location filename="../src/updatechecker.cpp" line="1102" />
      <location filename="../src/updatechecker.cpp" line="1135" />
      <source>Update</source>
      <translation>更新</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="745" />
      <source>Version %1 is available. Download and install?</source>
      <translation>发现版本 %1。下载并安装？</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="744" />
      <source>Version %1 found. Download and install?</source>
      <translation>找到版本 %1。下载并安装？</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="787" />
      <location filename="../src/updatechecker.cpp" line="925" />
      <source>The server did not return an installer file.</source>
      <translation>服务器未返回安装包。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="795" />
      <location filename="../src/updatechecker.cpp" line="811" />
      <source>The downloaded file size does not match the server response.</source>
      <translation>下载的文件大小与服务器响应不一致。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="803" />
      <source>Failed to save the installer.</source>
      <translation>无法保存安装包。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="869" />
      <source>Failed to download the update: %1</source>
      <translation>无法下载更新：%1</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="870" />
      <source>Failed to check for updates: %1</source>
      <translation>无法检查更新：%1</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="885" />
      <source>Failed to download the update: timed out.</source>
      <translation>无法下载更新：等待超时。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="886" />
      <source>Failed to check for updates: timed out.</source>
      <translation>无法检查更新：等待超时。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="911" />
      <source>The installer file is not on the website yet.</source>
      <translation>网站上还没有安装包。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="913" />
      <source>The server rejected the request parameters.</source>
      <translation>服务器未接受请求参数。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="915" />
      <source>Unknown program name.</source>
      <translation>未知的程序名。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="917" />
      <source>Unknown system.</source>
      <translation>未知的系统。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="919" />
      <source>No build for this architecture.</source>
      <translation>没有此位数的版本。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="921" />
      <source>The server rejected the version number.</source>
      <translation>服务器未接受版本号。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="929" />
      <source>Failed to download the update (%1).</source>
      <translation>无法下载更新（%1）。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="930" />
      <source>Update check failed (%1).</source>
      <translation>检查更新失败（%1）。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1043" />
      <source>Downloading update…</source>
      <translation>正在下载更新…</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1106" />
      <location filename="../src/updatechecker.cpp" line="1141" />
      <source>OK</source>
      <translation>确定</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1122" />
      <source>Yes</source>
      <translation>是</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1123" />
      <source>No</source>
      <translation>否</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1137" />
      <source>Enter the password to install the update.</source>
      <translation>请输入密码以安装更新。</translation>
    </message>
    <message>
      <location filename="../src/updatechecker.cpp" line="1142" />
      <source>Cancel</source>
      <translation>取消</translation>
    </message>
  </context>
  <context>
    <name>UsageStatsWidget</name>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="14" />
      <source>Executor</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="18" />
      <source>Executors</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="20" />
      <source>Tools</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="22" />
      <source>Other</source>
      <translation>其他</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="162" />
      <source>Requests</source>
      <translation>请求</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="163" />
      <source>Prompt</source>
      <translation>提示</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="164" />
      <source>Completion</source>
      <translation>补全</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="165" />
      <source>Total</source>
      <translation>总计</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="198" />
      <source>Token mix</source>
      <translation>令牌构成</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="243" />
      <source>prompt %1  ·  completion %2  ·  prefix cache %3%</source>
      <translation>提示 %1  ·  补全 %2  ·  前缀缓存 %3%</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="253" />
      <source>By role</source>
      <translation>按角色</translation>
    </message>
    <message>
      <location filename="../src/usagestatswidget.cpp" line="269" />
      <source>No data yet</source>
      <translation>暂无数据</translation>
    </message>
  </context>
  <context>
    <name>Worker</name>
    <message>
      <location filename="../src/worker.cpp" line="613" />
      <source>Tool</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="617" />
      <source>Executor</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="638" />
      <source>User</source>
      <translation>用户</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1184" />
      <source>Subtree budget exhausted.
Tool batches: %1 / %2. Time: ≈%3 / %4 min.
Reset the limits (+%5 batches, +%6 min) and continue creating children?</source>
      <translation>子树预算已用尽。
工具批次：%1 / %2。时间：≈%3 / %4 分钟。
要重置限制（+%5 批次，+%6 分钟）并继续创建子级吗？</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1384" />
      <source>worker stopped</source>
      <translation>执行器已停止</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1430" />
      <source>worker stopped, work ended</source>
      <translation>执行器已停止，工作已结束</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="1626" />
      <source>Report sent to %1: %2 characters.</source>
      <translation>报告已发送给 %1：%2 个字符。</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2712" />
      <source>The child worker ended its turn and did not send a report to the parent (complete_task was not called).
Continue working or finish the task?</source>
      <translation>子工作器结束了回合且未向父级发送报告（未调用 complete_task）。
继续工作还是结束任务？</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2726" />
      <source>The worker is waiting for your approval to call a function.</source>
      <translation>执行器正在等待你批准调用函数。</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2728" />
      <source>The worker is waiting for a decision: continue after the error.</source>
      <translation>执行器正在等待决定：出错之后是否继续。</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2746" />
      <source>The worker is waiting for reports from child workers, but they are not working.</source>
      <translation>执行器正在等待子执行器的报告，但它们没有在工作。</translation>
    </message>
    <message>
      <location filename="../src/worker.cpp" line="2753" />
      <source>Continue working or finish the task?</source>
      <translation>继续工作还是结束任务？</translation>
    </message>
    <message>
      <source>The agent is still busy after waiting; nothing was sent.</source>
      <translation>等待后代理仍忙碌；未发送任何内容。</translation>
    </message>
  </context>
  <context>
    <name>WorkerGraphWidget</name>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="61" />
      <source>Worker</source>
      <translation>工作者</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="64" />
      <location filename="../src/workergraphwidget.cpp" line="364" />
      <source>Tool</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="68" />
      <location filename="../src/workergraphwidget.cpp" line="368" />
      <source>Executor</source>
      <translation>执行者</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="70" />
      <location filename="../src/workergraphwidget.cpp" line="370" />
      <source> · interlocutor</source>
      <translation> · 对话者</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="72" />
      <location filename="../src/workergraphwidget.cpp" line="372" />
      <source> · group</source>
      <translation> · 群组</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="74" />
      <source> · </source>
      <translation> · </translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="85" />
      <source>running</source>
      <translation>运行中</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="87" />
      <source>waiting for approval</source>
      <translation>等待授权</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="89" />
      <source>waiting for children</source>
      <translation>等待子工作者</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="91" />
      <source>waiting to continue</source>
      <translation>等待继续</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="93" />
      <source>completed</source>
      <translation>已完成</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="95" />
      <source>Error</source>
      <translation>错误</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="97" />
      <source>queued</source>
      <translation>排队中</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="100" />
      <source>idle</source>
      <translation>空闲</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="147" />
      <location filename="../src/workergraphwidget.cpp" line="677" />
      <source>Mouse wheel — zoom, drag — pan, 0 — reset</source>
      <translation>滚轮 — 缩放，拖拽 — 平移，0 — 重置</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="285" />
      <source>Tools</source>
      <translation>工具</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="387" />
      <source>model: %1</source>
      <translation>模型：%1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="394" />
      <source>busy</source>
      <translation>忙碌</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="394" />
      <source>free</source>
      <translation>空闲</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="397" />
      <source>, queued: %1</source>
      <translation>，排队：%1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="414" />
      <source>Profile: %1</source>
      <translation>配置：%1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="424" />
      <source>waiting for: %1</source>
      <translation>等待：%1</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="424" />
      <source>, </source>
      <translation>, </translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="544" />
      <source>Model profile</source>
      <translation>模型配置</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="553" />
      <source>(no profiles in settings)</source>
      <translation>（设置中无配置）</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="577" />
      <source>Interrupt worker</source>
      <translation>停止工作者</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="580" />
      <source>Send report to parent</source>
      <translation>向父级发送报告</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="585" />
      <source>Delete tool</source>
      <translation>删除工具</translation>
    </message>
    <message>
      <location filename="../src/workergraphwidget.cpp" line="595" />
      <source>Delete worker</source>
      <translation>删除工作者</translation>
    </message>
    <message>
      <source>error</source>
      <translation>错误</translation>
    </message>
  </context>
  <context>
    <name>WorkerManager</name>
    <message>
      <location filename="../src/workermanager.cpp" line="1068" />
      <source>Worker %1</source>
      <translation>工作者-%1</translation>
    </message>
    <message>
      <location filename="../src/workermanager.cpp" line="1614" />
      <location filename="../src/workermanager.cpp" line="1732" />
      <source>Group</source>
      <translation>群组</translation>
    </message>
  </context>
  <context>
    <name>AboutDialog</name>
    <message>
      <source>About</source>
      <translation>关于</translation>
    </message>
    <message>
      <source>Version %1</source>
      <translation>版本 %1</translation>
    </message>
    <message>
      <source>Built: %1</source>
      <translation>构建时间：%1</translation>
    </message>
    <message>
      <source>Check for updates</source>
      <translation>检查更新</translation>
    </message>
    <message>
      <source>Copy version info</source>
      <translation>复制版本信息</translation>
    </message>
    <message>
      <source>Copied</source>
      <translation>已复制</translation>
    </message>
    <message>
      <source>Checking for updates…</source>
      <translation>正在检查更新…</translation>
    </message>
    <message>
      <source>© %1 %2. All rights reserved. · %3</source>
      <translation>© %1 %2。保留所有权利。· %3</translation>
    </message>
  </context>
  <context>
    <name>ToolCatalog</name>
    <message>
      <source>Чтение файла</source>
      <translation>读取文件</translation>
    </message>
    <message>
      <source>Список каталога</source>
      <translation>列出目录</translation>
    </message>
    <message>
      <source>Поиск в проекте</source>
      <translation>项目内搜索</translation>
    </message>
    <message>
      <source>Поиск в файлах</source>
      <translation>文件内搜索</translation>
    </message>
    <message>
      <source>Создание файла</source>
      <translation>创建文件</translation>
    </message>
    <message>
      <source>Запись файла</source>
      <translation>写入文件</translation>
    </message>
    <message>
      <source>Замена в файле</source>
      <translation>替换文件内容</translation>
    </message>
    <message>
      <source>Удаление файла</source>
      <translation>删除文件</translation>
    </message>
    <message>
      <source>Переименование файла</source>
      <translation>重命名文件</translation>
    </message>
    <message>
      <source>Текст PDF</source>
      <translation>PDF 文本</translation>
    </message>
    <message>
      <source>Картинка страницы PDF</source>
      <translation>PDF 页面图片</translation>
    </message>
    <message>
      <source>Команда</source>
      <translation>运行命令</translation>
    </message>
    <message>
      <source>Запрос разрешения</source>
      <translation>请求权限</translation>
    </message>
    <message>
      <source>Поиск в сети</source>
      <translation>网络搜索</translation>
    </message>
    <message>
      <source>Текст страницы</source>
      <translation>读取网页</translation>
    </message>
    <message>
      <source>План работы</source>
      <translation>工作计划</translation>
    </message>
    <message>
      <source>Делегирование</source>
      <translation>委派任务</translation>
    </message>
    <message>
      <source>Дочерние воркеры</source>
      <translation>子工作器列表</translation>
    </message>
    <message>
      <source>Результат дочернего</source>
      <translation>子工作器报告</translation>
    </message>
    <message>
      <source>Закрытие дочернего</source>
      <translation>关闭子工作器</translation>
    </message>
    <message>
      <source>Создать инструмент</source>
      <translation>创建工具</translation>
    </message>
    <message>
      <source>Удаление инструмента</source>
      <translation>删除工具</translation>
    </message>
    <message>
      <source>Запуск инструмента</source>
      <translation>运行工具</translation>
    </message>
    <message>
      <source>Завершение задачи</source>
      <translation>完成任务</translation>
    </message>
    <message>
      <source>Завершить задачу с отчётом</source>
      <translation>完成任务并提交报告</translation>
    </message>
    <message>
      <source>Добавить в группу</source>
      <translation>添加小组成员</translation>
    </message>
    <message>
      <source>Участники группы</source>
      <translation>小组成员</translation>
    </message>
    <message>
      <source>Реплика в группе</source>
      <translation>小组发言</translation>
    </message>
    <message>
      <source>Ожидание группы</source>
      <translation>等待小组</translation>
    </message>
    <message>
      <source>Конец хода</source>
      <translation>结束回合</translation>
    </message>
    <message>
      <source>Предложение группе</source>
      <translation>小组提议</translation>
    </message>
    <message>
      <source>Голос в группе</source>
      <translation>小组投票</translation>
    </message>
    <message>
      <source>Вопрос пользователю</source>
      <translation>询问用户</translation>
    </message>
    <message>
      <source>Чтение настроек</source>
      <translation>读取设置</translation>
    </message>
    <message>
      <source>Правка настроек</source>
      <translation>修改设置</translation>
    </message>
    <message>
      <source>Предложение решения</source>
      <translation>提出决策</translation>
    </message>
  </context>
  <context>
    <name>AppLocale</name>
    <message>
      <source>Dark</source>
      <translation>深色主题</translation>
    </message>
    <message>
      <source>Light</source>
      <translation>浅色主题</translation>
    </message>
  </context>
  <context>
    <name>ToolCatalog</name>
    <message>
      <source>Read file</source>
      <translation>读取文件</translation>
    </message>
    <message>
      <source>Reads project text files. One call can pass several paths. For a long file the first line and the line count are set; the reply hints how to continue reading. mode=outline gives declarations with line ranges, symbol=NAME only the body of one function, since=HASH only what changed since your previous call.</source>
      <translation>读取项目中的文本文件。一次调用可以传入多个路径。长文件需设置起始行和行数；回复会提示如何继续读取。mode=outline 返回带行范围的声明，symbol=名称 只返回一个函数的正文，since=哈希 只返回自上次调用以来的改动。</translation>
    </message>
    <message>
      <source>List directory</source>
      <translation>目录列表</translation>
    </message>
    <message>
      <source>Shows the project directory tree as text: two spaces per level, a slash after a folder, a size after a file. depth 1 to 3, at most 200 entries, optional glob such as *.cpp.</source>
      <translation>以文本显示项目目录树：每层两个空格，文件夹后加斜杠，文件后加大小。depth 为 1 到 3，最多 200 条，可选 glob，例如 *.cpp。</translation>
    </message>
    <message>
      <source>Session state</source>
      <translation>会话状态</translation>
    </message>
    <message>
      <source>Shows the state of the session in one block: how many workers run and wait, the budgets of the tree, and which file each worker holds.</source>
      <translation>用一个区块显示会话状态：有多少个工作器在运行和等待、子树的预算，以及每个工作器占用的文件。</translation>
    </message>
    <message>
      <source>Search in project</source>
      <translation>项目内搜索</translation>
    </message>
    <message>
      <source>Searches an exact substring across project files. You can set a folder, a name mask (for example *.cpp;*.h) and up to eight patterns at once. Returns up to 200 hits with several lines around. Skips PDF.</source>
      <translation>在项目文件中搜索精确子串。可以指定文件夹、文件名掩码（例如 *.cpp;*.h）以及一次最多八个字符串。返回最多 200 个匹配及前后若干行。不扫描 PDF。</translation>
    </message>
    <message>
      <source>Search in files</source>
      <translation>文件内搜索</translation>
    </message>
    <message>
      <source>Searches explicitly named files (no more than 32) for an exact substring or a regular expression. The expression is applied to each line separately. Up to 200 hits.</source>
      <translation>在明确指定的文件（不超过 32 个）中搜索精确子串或正则表达式。表达式逐行应用。最多 200 个匹配。</translation>
    </message>
    <message>
      <source>Create file</source>
      <translation>创建文件</translation>
    </message>
    <message>
      <source>Creates new text files in the project. One call can pass several path-and-content pairs. A path outside the project needs confirmation. Scratch files go to ___project___/tmp.</source>
      <translation>在项目中创建新的文本文件。一次调用可以传入多组路径和内容。项目之外的路径需要确认。草稿文件放在 ___project___/tmp。</translation>
    </message>
    <message>
      <source>Write file</source>
      <translation>写入文件</translation>
    </message>
    <message>
      <source>Writes or fully overwrites project text files. Several files in one call. A path outside the project needs confirmation.</source>
      <translation>写入或完全重写项目的文本文件。一次调用可处理多个文件。项目之外的路径需要确认。</translation>
    </message>
    <message>
      <source>Replace in file</source>
      <translation>文件内替换</translation>
    </message>
    <message>
      <source>Replaces text in one project file: an exact fragment, or a regular expression when regex=true. If the fragment occurs more than once, the file is not changed until replacing all occurrences is enabled. Empty new text deletes the fragment. With regex=true the replacement may use \1 or $1 capture groups. If the fragment is missing, the file stays as it was.</source>
      <translation>在单个项目文件中替换文本：精确片段，或在 regex=true 时使用正则表达式。如果片段出现多次，在启用替换所有匹配项之前文件不会更改。新的文本为空时删除该片段。regex=true 时替换内容可以使用 \1 或 $1 捕获组。如果找不到片段，文件保持原样。</translation>
    </message>
    <message>
      <source>Delete file</source>
      <translation>删除文件</translation>
    </message>
    <message>
      <source>Deletes a file. Does not delete a directory. A path outside the project needs confirmation.</source>
      <translation>删除文件。不删除目录。项目之外的路径需要确认。</translation>
    </message>
    <message>
      <source>Rename file</source>
      <translation>重命名文件</translation>
    </message>
    <message>
      <source>Renames or moves a file. Does not overwrite an existing file. Does not rename directories.</source>
      <translation>重命名或移动文件。不覆盖已存在的文件。不重命名目录。</translation>
    </message>
    <message>
      <source>PDF text</source>
      <translation>PDF 文本</translation>
    </message>
    <message>
      <source>Extracts text from a PDF in the project or from an http(s) address. Decodes Flate and LZW compression. A slice can be taken: from which character and how many. A download by address asks permission the same way as a web search.</source>
      <translation>从项目中的 PDF 或 http(s) 地址提取文本。支持 Flate 和 LZW 压缩。可以只取片段：从哪个字符开始、取多少。按地址下载与网络搜索一样需要用户许可。</translation>
    </message>
    <message>
      <source>PDF page image</source>
      <translation>PDF 页面图片</translation>
    </message>
    <message>
      <source>Renders PDF pages to PNG at 36 to 300 dots per inch. Pages are set by number, by range 1-3 or by list 1,4; at most 12 at a time. The files go to the given folder or to ___project___/tmp, and they can be shown in chat as a picture.</source>
      <translation>将 PDF 页面渲染为 PNG，分辨率为每英寸 36 到 300 点。页面可用编号、1-3 这样的范围或 1,4 这样的列表指定；单次最多 12 页。文件保存到指定文件夹或 ___project___/tmp，并可在聊天中以图片形式显示。</translation>
    </message>
    <message>
      <source>Command</source>
      <translation>命令</translation>
    </message>
    <message>
      <source>Runs shell commands in a real terminal window: the command is typed into a shell on a pseudo terminal, the output is read and the window is closed when the command ends. Several independent commands can be passed in one call. The user confirms a program and paths outside the project. The filter argument keeps only matching output lines before file:line extraction and before truncation: words are fixed words (case-insensitive), regex is a regular expression. Without filter the reply is unchanged. If the program waits for an input line, the last lines are shown to the user and the answer is written to its stdin. For window programs and servers the background mode is used.</source>
      <translation>在真实的终端窗口中运行 shell 命令：命令被输入到伪控制台上的 shell，读取输出，命令结束后关闭窗口。一次调用可以传入多条相互独立的命令。程序以及项目之外的路径由用户确认。参数 filter 在提取 file:line 和截断之前只保留匹配的输出行：words 为固定单词（不区分大小写），regex 为正则表达式。没有 filter 时结果不变。若程序等待输入一行，最后几行会显示给用户，用户的回答写入其标准输入。窗口程序和服务器以后台模式启动。</translation>
    </message>
    <message>
      <source>Terminal: type text</source>
      <translation>终端：输入文本</translation>
    </message>
    <message>
      <source>Types text into the interactive terminal window: a real shell on a pseudo terminal. Enter is sent unless the call says otherwise. The window is created hidden when it does not exist yet, and the user opens it from the terminal list. Use it for programs that ask questions: ssh, password prompts, editors, installers.</source>
      <translation>向交互式终端窗口（伪控制台上的真实 shell）输入文本。除非调用另有说明，否则发送回车。窗口不存在时会以隐藏方式创建，用户从终端列表中打开它。适用于会提问的程序：ssh、密码提示、编辑器、安装程序。</translation>
    </message>
    <message>
      <source>Terminal: read screen</source>
      <translation>终端：读取屏幕</translation>
    </message>
    <message>
      <source>Returns the last rows of the interactive terminal screen (1 to 200, default 40). Read it after terminal_write to see a prompt, a password question or the output of an interactive program. The command window of run_command is a different window.</source>
      <translation>返回交互式终端屏幕的最后几行（1 到 200，默认 40）。请在 terminal_write 之后读取，以查看提示符、密码询问或交互式程序的输出。run_command 的命令窗口是另一个窗口。</translation>
    </message>
    <message>
      <source>Ask permission</source>
      <translation>请求许可</translation>
    </message>
    <message>
      <source>Asks the user for permission before an action: a web search when the tool does not run it itself, and also deletion, renaming, overwriting and other destructive file changes. The answer is approved or rejected. The Always option remembers the program.</source>
      <translation>在执行动作前询问用户许可：由非工具本身执行的网络搜索，以及删除、重命名、覆盖文件和其他危险的文件改动。回答为已允许或已拒绝。“总是”选项会记住该程序。</translation>
    </message>
    <message>
      <source>Web search</source>
      <translation>网络搜索</translation>
    </message>
    <message>
      <source>Searches the internet and returns titles, addresses and short snippets. A snippet without a number, date or fact does not replace the page: the page is read in a separate call. The engine is set by the call: DuckDuckGo, Bing, Google or Yandex. Results from 1 to 30. The first call is confirmed by the user. If the result list was not parsed, that does not mean the web is empty.</source>
      <translation>搜索互联网并返回标题、地址和简短摘要。没有数字、日期或事实的摘要不能代替网页：网页需另一次调用读取。搜索引擎由调用指定：DuckDuckGo、Bing、Google 或 Yandex。结果数量 1 到 30。首次调用由用户确认。结果未被解析并不代表网上没有内容。</translation>
    </message>
    <message>
      <source>Web</source>
      <translation>网页</translation>
    </message>
    <message>
      <source>Launch browser</source>
      <translation>启动浏览器</translation>
    </message>
    <message>
      <source>Starts a headless Chromium-based browser with the DevTools port open and returns the endpoint. One browser serves the whole program: a second call returns the running process. The browser is found by the browser/path setting, the UNIQUE_BROWSER variable, or the usual folders of Chrome, Edge, Chromium, Brave, Vivaldi, Opera and Yandex Browser.</source>
      <translation>启动基于 Chromium 的无头浏览器并打开 DevTools 端口，返回调试端点。整个程序共用一个浏览器：第二次调用返回已在运行的进程。浏览器按 browser/path 设置、UNIQUE_BROWSER 变量或 Chrome、Edge、Chromium、Brave、Vivaldi、Opera、Yandex Browser 的常用目录查找。</translation>
    </message>
    <message>
      <source>Attach to a browser</source>
      <translation>连接到浏览器</translation>
    </message>
    <message>
      <source>Connects to a browser that is already running with --remote-debugging-port and a separate --user-data-dir, and switches to the tab named by target. Nothing is started; the process stays foreign.</source>
      <translation>连接到已用 --remote-debugging-port 和单独的 --user-data-dir 启动的浏览器，并切换到 target 指定的标签页。不会启动任何程序，该进程仍属于外部。</translation>
    </message>
    <message>
      <source>Open tabs</source>
      <translation>打开的标签页</translation>
    </message>
    <message>
      <source>Lists the open tabs of the connected browser with id, kind, title, address and the chosen one.</source>
      <translation>列出已连接浏览器中打开的标签页：编号、类型、标题、地址以及当前选中的那个。</translation>
    </message>
    <message>
      <source>Browser status</source>
      <translation>浏览器状态</translation>
    </message>
    <message>
      <source>Reports whether the headless browser runs, its family, executable, DevTools port, endpoint, profile folder, version and the pages that are open.</source>
      <translation>说明无头浏览器是否在运行，并给出其家族、可执行文件、DevTools 端口、端点、配置目录、版本以及已打开的页面。</translation>
    </message>
    <message>
      <source>Open page</source>
      <translation>打开页面</translation>
    </message>
    <message>
      <source>Opens an address in the headless browser and waits for the load event. A local page (file:///, localhost, 127.0.0.1) opens at once; an outside address needs the user's confirmation, like a web search. Returns the final address and the page title.</source>
      <translation>在无头浏览器中打开地址并等待加载完成。本地页面（file:///、localhost、127.0.0.1）立即打开；外部地址需要用户确认，与网络搜索相同。返回最终地址和页面标题。</translation>
    </message>
    <message>
      <source>Page screenshot</source>
      <translation>页面截图</translation>
    </message>
    <message>
      <source>Saves a PNG of the open page; full_page also captures the part below the viewport. The file goes to the given project path, otherwise to ___project___/tmp. The browser has to be running: call browser_open first.</source>
      <translation>把当前页面保存为 PNG；full_page 还会截取视口以下的部分。文件写入给定的项目路径，否则写入 ___project___/tmp。浏览器必须已在运行：先调用 browser_open。</translation>
    </message>
    <message>
      <source>Close browser</source>
      <translation>关闭浏览器</translation>
    </message>
    <message>
      <source>Closes the headless browser and deletes its throwaway profile. Safe to call when the browser is already closed.</source>
      <translation>关闭无头浏览器并删除其临时配置目录。浏览器已关闭时调用也安全。</translation>
    </message>
    <message>
      <source>Page structure</source>
      <translation>页面结构</translation>
    </message>
    <message>
      <source>Shows the structure of the open page: a compact tag tree with id and classes, or the HTML of one node when a selector is given. depth limits the levels.</source>
      <translation>显示当前页面的结构：带 id 和 class 的精简标签树；给出选择器时返回该节点的 HTML。depth 限制层级。</translation>
    </message>
    <message>
      <source>Page text</source>
      <translation>页面文本</translation>
    </message>
    <message>
      <source>Returns the visible text of the page or of one node, cut at 20000 characters with an explicit truncation mark.</source>
      <translation>返回页面或某个节点的可见文本，超过 20000 个字符时截断并明确标出。</translation>
    </message>
    <message>
      <source>Computed style</source>
      <translation>计算样式</translation>
    </message>
    <message>
      <source>Returns the computed style of a node as the browser calculates it, plus the bounding box: display, position, size, margins, paddings, fonts, colours, borders, overflow, opacity, z-index and the flex or grid properties of a layout box.</source>
      <translation>返回浏览器计算出的节点样式和边界框：display、position、尺寸、外边距、内边距、字体、颜色、边框、overflow、透明度、z-index，以及布局盒的 flex 或 grid 属性。</translation>
    </message>
    <message>
      <source>Evaluate in page</source>
      <translation>在页面中执行</translation>
    </message>
    <message>
      <source>Runs one JavaScript expression in the page with returnByValue and awaitPromise; a thrown error comes back as a short readable line.</source>
      <translation>在页面中以 returnByValue 和 awaitPromise 执行一个 JavaScript 表达式；抛出的错误以简短可读的一行返回。</translation>
    </message>
    <message>
      <source>Console lines</source>
      <translation>控制台输出</translation>
    </message>
    <message>
      <source>Returns the console and log lines collected since the page was opened: level, text, source and line. only_errors keeps the errors only.</source>
      <translation>返回自页面打开以来收集的控制台和日志行：级别、文本、来源和行号。only_errors 只保留错误。</translation>
    </message>
    <message>
      <source>Network requests</source>
      <translation>网络请求</translation>
    </message>
    <message>
      <source>Returns the requests of the page: method, address, status, resource type, mime type and size. only_failed keeps failures and 4xx/5xx answers.</source>
      <translation>返回页面的请求：方法、地址、状态、资源类型、mime 类型和大小。only_failed 只保留失败和 4xx/5xx 响应。</translation>
    </message>
    <message>
      <source>Click the node</source>
      <translation>点击节点</translation>
    </message>
    <message>
      <source>Scrolls the node into view, clicks its centre, waits and reports the address and the title before and after the click.</source>
      <translation>把节点滚动到可见区域，点击其中心，等待后报告点击前后的地址和标题。</translation>
    </message>
    <message>
      <source>Read page text</source>
      <translation>网页文本</translation>
    </message>
    <message>
      <source>Reads http(s) pages as text. One address goes to url, up to 30 addresses go to urls in one call. The addresses come from search results, not the search result page itself. The first call is confirmed by the user, and the Always option then covers the search, this reading and PDF downloads. You can set from which character each page is read and how much. The batch shares the total text volume, so with many addresses each page is shorter. A title and a short excerpt are not a fact.</source>
      <translation>以文本方式读取 http(s) 页面。一个地址传给 url，最多 30 个地址放在 urls 中一次调用传入。地址取自搜索结果的链接，而不是搜索结果页本身。首次调用由用户确认，“总是”选项随后覆盖搜索、本次读取和 PDF 下载。可以为每个页面指定从哪个字符开始读取以及读取多少。一次批量请求共享总文本量，因此地址越多每页越短。标题和简短摘录不是事实。</translation>
    </message>
    <message>
      <source>Work plan</source>
      <translation>工作计划</translation>
    </message>
    <message>
      <source>Records the plan of the current task, then the plan is carried out. For each part it is stated whether to do it itself, hand it to a child worker or make a repeating step a tool. If this call is not in the specialization, the plan step is skipped.</source>
      <translation>记录当前任务的计划，随后执行该计划。对每个部分需说明：自己做、交给子工作者，还是把重复的步骤做成工具。若该调用不在专长范围内，计划中的这一步会被跳过。</translation>
    </message>
    <message>
      <source>Delegate task</source>
      <translation>委派任务</translation>
    </message>
    <message>
      <source>Creates a child worker for a part that is cheaper as its own chat: a large independent piece, a lack of context, another modality (image, speech, audio, video). A short lookup stays here. An already finished child can be called again.</source>
      <translation>为更适合单独对话的部分创建子工作者：大的独立片段、上下文不足、其他模态（图片、语音、音频、视频）。简短的查找留在这里。已完成的子工作者可以再次调用。</translation>
    </message>
    <message>
      <source>Child workers</source>
      <translation>子工作者列表</translation>
    </message>
    <message>
      <source>A list of direct child workers: identifier, type, state and task. The identifier is needed to continue the same worker, including one that has already finished.</source>
      <translation>直接子工作者列表：标识、类型、状态和任务。标识用于继续同一个工作者，包括已经完成工作的那一个。</translation>
    </message>
    <message>
      <source>Child result</source>
      <translation>子工作者结果</translation>
    </message>
    <message>
      <source>The full report of one direct child worker. A short report also arrives by itself but may be clipped; this call reads it in full.</source>
      <translation>某个直接子工作者的完整报告。简短报告也会自动送达，但可能被截断；该调用可完整读取。</translation>
    </message>
    <message>
      <source>Dismiss child worker</source>
      <translation>关闭子工作者</translation>
    </message>
    <message>
      <source>Removes a finished or temporary direct child worker together with its descendants. A worker with a still running assignment is not dismissed.</source>
      <translation>移除已完成或临时的直接子工作者及其后代。仍在执行任务的工作者不会被关闭。</translation>
    </message>
    <message>
      <source>Create tool</source>
      <translation>创建工具</translation>
    </message>
    <message>
      <source>Creates a shared tool for a narrow job that will repeat: fetch, parse, build, lint, convert, batch edit. A one-off step is not made a tool. A created tool can be deleted with the delete_tool function.</source>
      <translation>为会重复的专门工作创建共享工具：下载、解析、构建、检查、转换、批量修改。一次性的步骤不这样做。创建的工具可用 delete_tool 函数删除。</translation>
    </message>
    <message>
      <source>Delete tool</source>
      <translation>删除工具</translation>
    </message>
    <message>
      <source>Deletes a shared tool by tool_id or by its exact name. A busy tool cannot be deleted — its current run must finish first. Deletes tools only, not workers.</source>
      <translation>按 tool_id 或准确的名称删除共享工具。正在使用的工具无法删除——必须先结束它当前的运行。只删除工具，不删除工作者。</translation>
    </message>
    <message>
      <source>Run tool</source>
      <translation>运行工具</translation>
    </message>
    <message>
      <source>Runs a shared tool and waits for its report. One worker calls it at a time, the others wait in a queue. A text tool receives the task in plain language. An image, audio, video, speech or embedding tool receives one JSON object with its parameters, not a chat instruction.</source>
      <translation>运行共享工具并等待其报告。同一时刻只有一个工作者调用它，其余排队等待。文本工具以文字形式接收任务。图片、音频、视频、语音或嵌入工具接收一个包含其参数的 JSON 对象，而不是聊天指令。</translation>
    </message>
    <message>
      <source>Complete task</source>
      <translation>完成任务</translation>
    </message>
    <message>
      <source>A child worker tells the parent that its part is done. The root worker does not have this call: it answers the user with a chat message.</source>
      <translation>子工作者告知父级它的部分已完成。根工作者没有该调用：它以聊天消息回复用户。</translation>
    </message>
    <message>
      <source>Finish task with report</source>
      <translation>完成任务并提交报告</translation>
    </message>
    <message>
      <source>The task counts as finished only with this call, and the report is required: the full report text for the user goes into the report argument. The report is delivered once — by this call; do not repeat it as separate reply text. A call without a report is rejected and the task stays unfinished.</source>
      <translation>只有通过该调用任务才算完成，并且报告是必需的：给用户的完整报告文本放在 report 参数中。报告只送达一次——通过该调用；不要再以单独的回复文本重复它。没有报告的调用会被拒绝，任务仍为未完成。</translation>
    </message>
    <message>
      <source>Add group member</source>
      <translation>添加群成员</translation>
    </message>
    <message>
      <source>Adds an interlocutor to the discussion group and creates the group if it does not exist yet. Each member must have its own model profile. Members speak in turn and do not create child workers.</source>
      <translation>将对话者加入讨论群，若群还不存在则创建它。每个成员必须使用各自的模型配置。成员轮流发言，且不创建子工作者。</translation>
    </message>
    <message>
      <source>Group members</source>
      <translation>群成员</translation>
    </message>
    <message>
      <source>The list of the members of your group: name, type, role, identifier and state.</source>
      <translation>自己所在群的成员列表：名称、类型、角色、标识和状态。</translation>
    </message>
    <message>
      <source>Speak in group</source>
      <translation>群内发言</translation>
    </message>
    <message>
      <source>The narrator answers with facts from the project or from a page opened after a search. A title and a short excerpt do not count as a fact. Do not repeat yourself.</source>
      <translation>主持人用项目中的事实或搜索结果打开的页面中的事实回答。标题和简短摘录不算事实。不要重复自己。</translation>
    </message>
    <message>
      <source>Await the group</source>
      <translation>等待群组</translation>
    </message>
    <message>
      <source>A member who does not need to speak or vote right now waits for its turn. This does not stop the others. The narrator and the one who must vote do not park with this call.</source>
      <translation>当前不需要发言或投票的成员等待自己的回合。这不会阻止其他人。主持人和必须投票的成员不通过该调用挂起。</translation>
    </message>
    <message>
      <source>End turn</source>
      <translation>结束回合</translation>
    </message>
    <message>
      <source>Passes the floor to the other side. The discussion continues until agreement. After a unanimous vote no new round is opened.</source>
      <translation>将发言权交给另一方。讨论持续到达成一致。一致投票通过后不会开启新的一轮。</translation>
    </message>
    <message>
      <source>Propose to group</source>
      <translation>向群组提议</translation>
    </message>
    <message>
      <source>The chief puts the shared answer to a vote when agreement already exists. A rejection continues the discussion. After a unanimous decision no new round is opened.</source>
      <translation>在已达成一致时，首席将共同结论提交投票。被拒绝则继续讨论。一致通过的决定之后不会开启新的一轮。</translation>
    </message>
    <message>
      <source>Vote in group</source>
      <translation>群内投票</translation>
    </message>
    <message>
      <source>A vote on the current proposal. Everyone approving ends the discussion. A rejection returns the floor to the debate until there is agreement.</source>
      <translation>对当前提案投票。全体同意则结束讨论。拒绝则回到争论，直到达成一致。</translation>
    </message>
    <message>
      <source>Ask the user</source>
      <translation>询问用户</translation>
    </message>
    <message>
      <source>Asks the user one question and waits for the answer. Several unknowns are listed in that same question. An empty answer or a cancel means the detail is still unknown: that part is not filled in with a guess.</source>
      <translation>向用户提出一个问题并等待回答。多个未知项在同一条问题中列出。空回答或取消表示该细节仍然未知：不要用猜测填补这一部分。</translation>
    </message>
    <message>
      <source>Read settings</source>
      <translation>读取设置</translation>
    </message>
    <message>
      <source>Reads the program or project settings: worker limits, action control flags, always allowed commands, model profiles, presets and MCP servers. The API key is not shown, only the fact that it is set. MCP servers (a user may write NCP) are program tool servers, not model profiles. Every read is confirmed by the user.</source>
      <translation>读取程序或项目的设置：工作者限制、操作控制开关、始终允许的命令、模型配置、预设和 MCP 服务器。API 密钥不显示，只显示是否已设置。MCP 服务器（也可能写作 NCP）是程序的工具服务器，不是模型配置。每次读取都由用户确认。</translation>
    </message>
    <message>
      <source>Edit settings</source>
      <translation>修改设置</translation>
    </message>
    <message>
      <source>Changes the program or project settings when a profile or a setting does not fit the task. The settings are read first. The user sees every field as an old value and a new value and confirms the write. The API key cannot be read or written. MCP servers are edited only in the program settings: they are not invented and ports are not scanned.</source>
      <translation>当配置或参数不适合任务时，修改程序或项目的设置。先读取设置。用户看到每个字段的旧值和新值并确认写入。API 密钥无法读取和写入。MCP 服务器只能在程序设置中修改：不要臆造它们，也不要扫描端口。</translation>
    </message>
    <message>
      <source>Propose decision</source>
      <translation>提出决策</translation>
    </message>
    <message>
      <source>Records a structured decision: which options were considered, which one was chosen, why and with what confidence. The result is saved in the project. The call exists only for a worker of the Decisions class; a checkbox on an ordinary text worker does not add it.</source>
      <translation>记录结构化的决策：考虑了哪些选项、选择了哪一个、原因以及把握程度。结果保存在项目中。只有 Decisions 类的工作者才有该调用；在普通文本工作者上勾选不会添加它。</translation>
    </message>
  </context>
  <context>
    <name>UserInterface</name>
    <message>
      <source>Running commands</source>
      <translation>正在执行的命令</translation>
    </message>
    <message>
      <source>Terminal — %1</source>
      <translation>终端 — %1</translation>
    </message>
    <message>
      <source>to parent</source>
      <translation>发给父级</translation>
    </message>
    <message>
      <source>to parent «%1»</source>
      <translation>发给父级「%1」</translation>
    </message>
    <message>
      <source>Worker</source>
      <translation>工作者</translation>
    </message>
    <message>
      <source>
[shell finished]
</source>
      <translation>
[shell 已结束]
</translation>
    </message>
  </context>
  <context>
    <name>SettingsTools</name>
    <message>
      <source>worker tree depth</source>
      <translation>工作器树深度</translation>
    </message>
    <message>
      <source>concurrent workers</source>
      <translation>并发工作器</translation>
    </message>
    <message>
      <source>model request timeout, s</source>
      <translation>模型请求超时，秒</translation>
    </message>
    <message>
      <source>confirm shell commands</source>
      <translation>确认 shell 命令</translation>
    </message>
    <message>
      <source>confirm files outside the project</source>
      <translation>确认项目外的文件</translation>
    </message>
    <message>
      <source>confirm system settings</source>
      <translation>确认系统设置</translation>
    </message>
  </context>
  <context>
    <name>LicenseDialog</name>
    <message>
      <source>License</source>
      <translation>许可证</translation>
    </message>
    <message>
      <source>The license text could not be loaded.</source>
      <translation>无法加载许可证文本。</translation>
    </message>
    <message>
      <source>Copy</source>
      <translation>复制</translation>
    </message>
    <message>
      <source>Close</source>
      <translation>关闭</translation>
    </message>
  </context>
<context>
    <name>DebugWindow</name>
    <message>
        <source>Debug window</source>
        <translation>调试窗口</translation>
    </message>
    <message>
        <source>Show forwarded context between workers</source>
        <translation>显示工作器之间转发的上下文</translation>
    </message>
    <message>
        <source>Worker</source>
        <translation>工作器</translation>
    </message>
    <message>
        <source>Show prefix</source>
        <translation>显示前缀</translation>
    </message>
    <message>
        <source>Worker prefix</source>
        <translation>工作器前缀</translation>
    </message>
    <message>
        <source>System prompt</source>
        <translation>系统提示词</translation>
    </message>
    <message>
        <source>The agent has no system prompt yet.</source>
        <translation>代理还没有系统提示词。</translation>
    </message>
    <message>
        <source>The agent is not created yet; the system prompt is not available.</source>
        <translation>代理尚未创建，系统提示词不可用。</translation>
    </message>
    <message>
        <source>The worker prefix is empty.</source>
        <translation>工作器前缀为空。</translation>
    </message>
    <message>
        <source>Confirm continuation of work</source>
        <translation>确认继续工作</translation>
    </message>
    <message>
        <source>Child worker answer</source>
        <translation>子工作器的回答</translation>
    </message>
    <message>
        <source>Forwarded context between workers</source>
        <translation>工作器之间转发的上下文</translation>
    </message>
    <message>
        <source>Continue</source>
        <translation>继续</translation>
    </message>
    <message>
        <source>Worker task</source>
        <translation>工作器任务</translation>
    </message>
    <message>
        <source>The worker task is empty.</source>
        <translation>工作器任务为空。</translation>
    </message>
    <message>
        <source>View worker requests</source>
        <translation>查看工作进程请求</translation>
    </message>
    <message>
        <source>View worker responses</source>
        <translation>查看工作进程响应</translation>
    </message>
    <message>
        <source>View autocomplete requests</source>
        <translation>查看自动补全请求</translation>
    </message>
    <message>
        <source>View autocomplete responses</source>
        <translation>查看自动补全响应</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>清除</translation>
    </message>
</context>
  <context>
    <name>HelpWindow</name>
    <message>
        <source>Help</source>
        <translation>帮助</translation>
    </message>
    <message>
        <source>Contents</source>
        <translation>目录</translation>
    </message>
    <message>
        <source>Search</source>
        <translation>搜索</translation>
    </message>
    <message>
        <source>Back</source>
        <translation>后退</translation>
    </message>
    <message>
        <source>Forward</source>
        <translation>前进</translation>
    </message>
    <message>
        <source>Page not found</source>
        <translation>未找到页面</translation>
    </message>
    <message>
        <source>Nothing found</source>
        <translation>未找到结果</translation>
    </message>
    <message>
        <source>User guide</source>
        <translation>用户指南</translation>
    </message>
    <message>
        <source>No such target: %1</source>
        <translation>未知的跳转目标：%1</translation>
    </message>
    <message>
        <source>The settings section is not known: %1</source>
        <translation>未知的设置分区：%1</translation>
    </message>
    <message>
        <source>No project is open: open a project first.</source>
        <translation>尚未打开项目：请先打开项目。</translation>
    </message>
    <message>
        <source>The project tree panel could not be shown: check the window layout.</source>
        <translation>无法显示项目文件树面板：请检查窗口的面板布局。</translation>
    </message>
    <message>
        <source>The target window could not be brought to the front: %1</source>
        <translation>无法将目标窗口置于前台：%1</translation>
    </message>
    <message>
        <source>Unknown menu: %1</source>
        <translation>未知的菜单：%1</translation>
    </message>
    <message>
        <source>Unknown menu item: %1</source>
        <translation>未知的菜单项：%1</translation>
    </message>
    <message>
        <source>No help pages were found.</source>
        <translation>未找到帮助页面。</translation>
    </message>
    <message>
        <source>The help is read from the directory next to the program. Check that these paths exist:</source>
        <translation>帮助从程序旁边的目录读取。请检查以下路径是否存在：</translation>
    </message>
    <message>
        <source>Expected directory: %1</source>
        <translation>期望的目录：%1</translation>
    </message>
    <message>
        <source>Expected index file: %1</source>
        <translation>期望的索引文件：%1</translation>
    </message>
  </context>
  <context>
    <name>DockTitleBar</name>
    <message>
        <source>Open help for this panel</source>
        <translation>打开此面板的帮助</translation>
    </message>
    <message>
        <source>Other panels</source>
        <translation>其他面板</translation>
    </message>
  </context>
  <context>
    <name>Hotkeys</name>
    <message>
      <source>New directory</source>
      <translation>新目录</translation>
    </message>
    <message>
      <source>Existing directory</source>
      <translation>已存在的目录</translation>
    </message>
    <message>
      <source>Open…</source>
      <translation>打开…</translation>
    </message>
    <message>
      <source>Open last project</source>
      <translation>打开上一个项目</translation>
    </message>
    <message>
      <source>Clear all</source>
      <translation>全部清除</translation>
    </message>
    <message>
      <source>Balance…</source>
      <translation>余额…</translation>
    </message>
    <message>
      <source>Settings</source>
      <translation>设置</translation>
    </message>
    <message>
      <source>Exit</source>
      <translation>退出</translation>
    </message>
    <message>
      <source>Main chat</source>
      <translation>主聊天</translation>
    </message>
    <message>
      <source>Team</source>
      <translation>团队</translation>
    </message>
    <message>
      <source>Journal</source>
      <translation>日志</translation>
    </message>
    <message>
      <source>Terminal</source>
      <translation>终端</translation>
    </message>
    <message>
      <source>Previous confirmation</source>
      <translation>上一个确认</translation>
    </message>
    <message>
      <source>Next confirmation</source>
      <translation>下一个确认</translation>
    </message>
    <message>
      <source>Project tree</source>
      <translation>项目树</translation>
    </message>
    <message>
      <source>Compress context</source>
      <translation>压缩上下文</translation>
    </message>
    <message>
      <source>Abort</source>
      <translation>中止</translation>
    </message>
    <message>
      <source>Report to parent</source>
      <translation>向父级报告</translation>
    </message>
    <message>
      <source>Create diagram</source>
      <translation>创建图</translation>
    </message>
    <message>
      <source>My diagram</source>
      <translation>我的图</translation>
    </message>
    <message>
      <source>Project settings…</source>
      <translation>项目设置…</translation>
    </message>
    <message>
      <source>Commit…</source>
      <translation>提交…</translation>
    </message>
    <message>
      <source>Push</source>
      <translation>推送</translation>
    </message>
    <message>
      <source>Pull</source>
      <translation>拉取</translation>
    </message>
    <message>
      <source>Create branch…</source>
      <translation>新建分支…</translation>
    </message>
    <message>
      <source>Switch branch…</source>
      <translation>切换分支…</translation>
    </message>
    <message>
      <source>Add</source>
      <translation>添加</translation>
    </message>
    <message>
      <source>User guide</source>
      <translation>用户指南</translation>
    </message>
    <message>
      <source>Statistics</source>
      <translation>统计</translation>
    </message>
    <message>
      <source>Check for updates</source>
      <translation>检查更新</translation>
    </message>
    <message>
      <source>License…</source>
      <translation>许可证…</translation>
    </message>
    <message>
      <source>About…</source>
      <translation>关于…</translation>
    </message>
    <message>
      <source>File</source>
      <translation>文件</translation>
    </message>
    <message>
      <source>Window</source>
      <translation>窗口</translation>
    </message>
    <message>
      <source>Worker</source>
      <translation>工作者</translation>
    </message>
    <message>
      <source>Project</source>
      <translation>项目</translation>
    </message>
    <message>
      <source>Version control</source>
      <translation>版本控制</translation>
    </message>
    <message>
      <source>Help</source>
      <translation>帮助</translation>
    </message>
    <message>
      <source>New blitz project</source>
      <translation>新建闪电项目</translation>
    </message>
    <message>
      <source>Close project</source>
      <translation>关闭项目</translation>
    </message>
    <message>
      <source>Blitz list</source>
      <translation>闪电列表</translation>
    </message>
  </context>
  <context>
    <name>LocalServer</name>
    <message>
      <source>Not enough video memory to start the local model %1 on the GPU: it needs about %2 MB and only %3 MB are available. Choose Auto or Processor only in Settings - Local models.</source>
      <translation>显存不足，无法在 GPU 上启动本地模型 %1：需要约 %2 MB，但只有 %3 MB 可用。请在 设置 - 本地模型 中选择“自动”或“仅处理器”。</translation>
    </message>
    <message>
      <source>The local model %1 did not start on the GPU (%2): it is started on the CPU.</source>
      <translation>本地模型 %1 未能在 GPU 上启动（%2）：改为在处理器上启动。</translation>
    </message>
    <message>
      <source>The GPU build of llama.cpp is not installed (%1): the local model %2 is started on the CPU. Run %3 to add it.</source>
      <translation>未安装 llama.cpp 的 GPU 版本（%1）：本地模型 %2 改在处理器上启动。请运行 %3 添加。</translation>
    </message>
    <message>
      <source>No video card usable by the Vulkan build of llama.cpp was found: the local model %1 is started on the CPU.</source>
      <translation>未找到可供 llama.cpp Vulkan 版本使用的显卡：本地模型 %1 改在处理器上启动。</translation>
    </message>
    <message>
      <source>Not enough video memory for the local model %1 (%2 MB needed, %3 MB available): it is started on the CPU.</source>
      <translation>本地模型 %1 显存不足（需要 %2 MB，可用 %3 MB）：改为在处理器上启动。</translation>
    </message>
    <message>
      <source>The llama.cpp server is missing: %1. Run %2 to download it.</source>
      <translation>未找到 llama.cpp 服务器：%1。请运行 %2 下载。</translation>
    </message>
    <message>
      <source>Not enough free memory to start the local model %1: it needs about %2 MB (%3 MB for the model plus %4 MB of reserve) and only %5 MB are free. Close other programs or stop another local model and try again.</source>
      <translation>可用内存不足，无法启动本地模型 %1：需要约 %2 MB（模型 %3 MB 加 %4 MB 预留），但仅剩 %5 MB 可用。请关闭其他程序或停止另一个本地模型后重试。</translation>
    </message>
    <message>
      <source>Unknown local model: %1</source>
      <translation>未知的本地模型：%1</translation>
    </message>
    <message>
      <source>Cannot start the local server %1: %2</source>
      <translation>无法启动本地服务器 %1：%2</translation>
    </message>
    <message>
      <source>The local server of %1 did not answer on port %2 within %3 seconds.</source>
      <translation>%1 的本地服务器未在 %3 秒内于端口 %2 上响应。</translation>
    </message>
    <message>
      <source>The process has ended: %1</source>
      <translation>进程已结束：%1</translation>
    </message>
    <message>
      <source>See the log %1.</source>
      <translation>请查看日志 %1。</translation>
    </message>
    <message>
      <source>The local model %1 is still loading.</source>
      <translation>本地模型 %1 仍在加载。</translation>
    </message>
    <message>
      <source>Port %1 of the local model %2 is taken by another program. Free the port or change it in config/models.ini.</source>
      <translation>本地模型 %2 的端口 %1 被其他程序占用。请释放该端口，或在 config/models.ini 中更改。</translation>
    </message>
    <message>
      <source>The local model %1 is not downloaded. Download it in Settings - Local models.</source>
      <translation>本地模型 %1 尚未下载。请在 设置 - 本地模型 中下载。</translation>
    </message>
    <message>
      <source>Port %1 of the local model %2 is taken by another program.</source>
      <translation>本地模型 %2 的端口 %1 被其他程序占用。</translation>
    </message>
    <message>
      <source>The local model %1 is not downloaded.</source>
      <translation>本地模型 %1 尚未下载。</translation>
    </message>
    <message>
      <source>The llama.cpp server is missing: %1.</source>
      <translation>缺少 llama.cpp 服务器：%1。</translation>
    </message>
    <message>
      <source>The local model %1 is starting.</source>
      <translation>本地模型 %1 正在启动。</translation>
    </message>
  </context>
  <context>
    <name>QWidgetTextControl</name>
    <message>
      <source>&amp;Copy</source>
      <translation>&amp;复制</translation>
    </message>
    <message>
      <source>&amp;Paste</source>
      <translation>&amp;粘贴</translation>
    </message>
  </context>
</TS>