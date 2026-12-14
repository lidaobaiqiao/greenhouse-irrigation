/* 课程设计报告模板生成脚本（Template-Following Mode：复刻学校 Qt 报告格式）
 * 结构：封面 → 成绩评定表 → 摘要(I) → Abstract(II) → 目录(III+) → 第1~5章(阿拉伯页码) → 参考文献 → 致谢
 * 运行：bun run generate.js   输出：E:\作业项目\课程设计报告\课程设计报告模板.docx
 */
const {
  Document, Packer, Paragraph, TextRun, Table, TableRow, TableCell,
  ImageRun, PageBreak, Header, Footer, PageNumber, NumberFormat, SectionType,
  AlignmentType, HeadingLevel, WidthType, BorderStyle, ShadingType,
  TableOfContents, HeightRule, VerticalAlign,
} = require("docx");
const fs = require("fs");
const path = require("path");

const OUT = process.argv[2] || "E:\\作业项目\\课程设计报告\\课程设计报告模板.docx";
const SCHOOL_IMG = path.join(__dirname, "assets", "school_name.png");

/* ---------- 通用常量与助手 ---------- */
const FONT_BODY = { ascii: "Times New Roman", eastAsia: "SimSun" };
const FONT_HEAD = { ascii: "Times New Roman", eastAsia: "SimHei" };
const FONT_KAI = { ascii: "Times New Roman", eastAsia: "KaiTi" };
const NB = { style: BorderStyle.NONE, size: 0, color: "auto" };
const LINE = { style: BorderStyle.SINGLE, size: 4, color: "000000" };

const pgSize = { width: 11906, height: 16838 };
const pgMargin = { top: 1440, bottom: 1440, left: 1701, right: 1417, header: 850, footer: 992 };

// 章节页眉：居中文字 + 下框线
function makeHeader(text) {
  return new Header({
    children: [new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { line: 240 },
      border: { bottom: { style: BorderStyle.SINGLE, size: 6, color: "000000", space: 2 } },
      children: [new TextRun({ text, size: 18, color: "000000", font: FONT_BODY })],
    })],
  });
}

// 页脚：居中页码（格式开关由 fix_footer_fields.py 后处理）
function makeFooter() {
  return new Footer({
    children: [new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { line: 240 },
      children: [new TextRun({ children: [PageNumber.CURRENT], size: 21, font: FONT_BODY })],
    })],
  });
}

function h1(text) {
  return new Paragraph({
    heading: HeadingLevel.HEADING_1,
    alignment: AlignmentType.CENTER,
    spacing: { before: 240, after: 360, line: 360 },
    children: [new TextRun({ text, bold: true, size: 32, color: "000000", font: FONT_HEAD })],
  });
}
function h2(text) {
  return new Paragraph({
    heading: HeadingLevel.HEADING_2,
    spacing: { before: 360, after: 200, line: 360 },
    children: [new TextRun({ text, bold: true, size: 28, color: "000000", font: FONT_HEAD })],
  });
}
function h3(text) {
  return new Paragraph({
    heading: HeadingLevel.HEADING_3,
    spacing: { before: 240, after: 120, line: 360 },
    children: [new TextRun({ text, bold: true, size: 24, color: "000000", font: FONT_HEAD })],
  });
}
// 正文段
function p(text, opts) {
  opts = opts || {};
  return new Paragraph({
    alignment: AlignmentType.JUSTIFIED,
    indent: { firstLine: 480 },
    spacing: { line: 360, after: opts.after || 0 },
    children: [new TextRun({ text, size: 24, color: "000000", font: FONT_BODY })],
  });
}
// 编号要点：加粗引导句 + 正文
function pNum(lead, rest) {
  return new Paragraph({
    alignment: AlignmentType.JUSTIFIED,
    indent: { firstLine: 480 },
    spacing: { line: 360 },
    children: [
      new TextRun({ text: lead, bold: true, size: 24, color: "000000", font: FONT_BODY }),
      new TextRun({ text: rest, size: 24, color: "000000", font: FONT_BODY }),
    ],
  });
}
// 圆点条目：加粗引导 + 说明
function bullet(lead, rest) {
  const runs = [new TextRun({ text: "• ", bold: true, size: 24, color: "000000", font: FONT_BODY })];
  if (lead) runs.push(new TextRun({ text: lead, bold: true, size: 24, color: "000000", font: FONT_BODY }));
  runs.push(new TextRun({ text: rest, size: 24, color: "000000", font: FONT_BODY }));
  return new Paragraph({
    alignment: AlignmentType.JUSTIFIED,
    indent: { left: 480 },
    spacing: { line: 360 },
    children: runs,
  });
}
// 表题（表上方，五号宋体居中）
function caption(text) {
  return new Paragraph({
    alignment: AlignmentType.CENTER,
    keepNext: true,
    spacing: { before: 200, after: 80, line: 300 },
    children: [new TextRun({ text, bold: true, size: 21, color: "000000", font: FONT_BODY })],
  });
}
// 三线表
function threeLineTable(headers, rows, colWidths) {
  const total = colWidths.reduce((a, b) => a + b, 0);
  const mkCell = (text, w, isHeader) => new TableCell({
    width: { size: Math.round(w / total * 100), type: WidthType.PERCENTAGE },
    borders: {
      top: NB, left: NB, right: NB,
      bottom: isHeader ? { style: BorderStyle.SINGLE, size: 2, color: "000000" } : NB,
    },
    margins: { top: 60, bottom: 60, left: 100, right: 100 },
    shading: isHeader ? { type: ShadingType.CLEAR, fill: "FFFFFF" } : undefined,
    children: [new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { line: 300 },
      children: [new TextRun({ text, bold: !!isHeader, size: 21, color: "000000", font: FONT_BODY })],
    })],
  });
  return new Table({
    width: { size: 100, type: WidthType.PERCENTAGE },
    alignment: AlignmentType.CENTER,
    borders: {
      top: { style: BorderStyle.SINGLE, size: 4, color: "000000" },
      bottom: { style: BorderStyle.SINGLE, size: 4, color: "000000" },
      left: NB, right: NB, insideHorizontal: NB, insideVertical: NB,
    },
    rows: [
      new TableRow({ tableHeader: true, cantSplit: true, children: headers.map((t, i) => mkCell(t, colWidths[i], true)) }),
      ...rows.map(r => new TableRow({ cantSplit: true, children: r.map((t, i) => mkCell(t, colWidths[i], false)) })),
    ],
  });
}
function spacer(before) {
  return new Paragraph({ spacing: { before, line: 240 }, children: [] });
}

/* ---------- 第一节：封面 ---------- */
function buildCover() {
  const img = fs.readFileSync(SCHOOL_IMG);
  const imgW = 370, imgH = Math.round(370 * 420 / 1520); // 保持纵横比

  const idBox = new Table({
    alignment: AlignmentType.RIGHT,
    width: { size: 34, type: WidthType.PERCENTAGE },
    borders: { top: LINE, bottom: LINE, left: LINE, right: LINE, insideHorizontal: NB, insideVertical: NB },
    rows: [new TableRow({
      cantSplit: true,
      children: [new TableCell({
        margins: { top: 40, bottom: 40, left: 120, right: 120 },
        children: [new Paragraph({
          alignment: AlignmentType.CENTER,
          spacing: { line: 300 },
          children: [new TextRun({ text: "学号：XXXXXXXXXXX", size: 21, color: "000000", font: FONT_BODY })],
        })],
      })],
    })],
  });

  const underline = { bottom: { style: BorderStyle.SINGLE, size: 4, color: "000000" }, top: NB, left: NB, right: NB };
  const noB = { top: NB, bottom: NB, left: NB, right: NB };
  const infoCell = (text, w, opts) => new TableCell({
    width: { size: w, type: WidthType.DXA },
    columnSpan: opts && opts.span ? opts.span : 1,
    borders: (opts && opts.underline) ? underline : noB,
    margins: { top: 60, bottom: 60, left: 80, right: 80 },
    verticalAlign: VerticalAlign.BOTTOM,
    children: [new Paragraph({
      alignment: (opts && opts.align) || AlignmentType.CENTER,
      spacing: { line: 320 },
      children: [new TextRun({ text, size: 28, color: "000000", font: opts && opts.kai ? FONT_KAI : FONT_BODY })],
    })],
  });

  const infoTable = new Table({
    alignment: AlignmentType.CENTER,
    width: { size: 6680, type: WidthType.DXA },
    borders: { top: NB, bottom: NB, left: NB, right: NB, insideHorizontal: NB, insideVertical: NB },
    rows: [
      new TableRow({ cantSplit: true, children: [
        infoCell("学　　院：", 3000, { align: AlignmentType.RIGHT }),
        infoCell("计算机与信息技术学院", 3680, { underline: true, span: 3 }),
      ]}),
      new TableRow({ cantSplit: true, children: [
        infoCell("专　　业：", 3000, { align: AlignmentType.RIGHT }),
        infoCell("物联网工程", 3680, { underline: true, span: 3 }),
      ]}),
      new TableRow({ cantSplit: true, children: [
        infoCell("年　　级：", 3000, { align: AlignmentType.RIGHT }),
        infoCell("2023级", 3680, { underline: true, span: 3 }),
      ]}),
      new TableRow({ cantSplit: true, children: [
        infoCell("姓　　名：", 3000, { align: AlignmentType.RIGHT }),
        infoCell("XXXXXXXXX", 3680, { underline: true, span: 3 }),
      ]}),
      new TableRow({ cantSplit: true, children: [
        infoCell("论文（设计）题目：", 3000, { align: AlignmentType.RIGHT }),
        infoCell("基于STM32与ESP32的大棚灌溉控制系统设计与实现", 3680, { underline: true, span: 3 }),
      ]}),
      new TableRow({ cantSplit: true, children: [
        infoCell("指导教师：", 3000, { align: AlignmentType.RIGHT }),
        infoCell("XXXXX", 1100, { underline: true }),
        infoCell("职称：", 1100, { align: AlignmentType.RIGHT }),
        infoCell("XXXXX", 1480, { underline: true }),
      ]}),
    ],
  });

  return [
    idBox,
    spacer(900),
    new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { line: 240 },
      children: [new ImageRun({ data: img, transformation: { width: imgW, height: imgH }, type: "png" })],
    }),
    spacer(600),
    new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { line: Math.ceil(28 * 23), lineRule: "atLeast", after: 200 },
      children: [new TextRun({ text: "XXXX课程设计", size: 56, bold: true, color: "000000", font: FONT_KAI })],
    }),
    spacer(1100),
    infoTable,
    spacer(1100),
    new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { line: Math.ceil(14 * 23), lineRule: "atLeast" },
      children: [new TextRun({ text: "2026 年 12 月 20 日", size: 28, color: "000000", font: FONT_BODY })],
    }),
  ];
}

/* ---------- 第二节：成绩评定表 ---------- */
function buildAssessment() {
  const cellP = (text, align, opts) => new Paragraph({
    alignment: align || AlignmentType.LEFT,
    spacing: { line: 360, before: opts && opts.before ? opts.before : 0 },
    children: [new TextRun({ text, size: 28, color: "000000", font: FONT_BODY })],
  });
  const pad = "\u3000";
  return [
    new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { before: 200, after: 300, line: Math.ceil(22 * 23), lineRule: "atLeast" },
      children: [new TextRun({ text: "成绩评定表", bold: true, size: 44, color: "000000", font: FONT_HEAD })],
    }),
    new Table({
      width: { size: 100, type: WidthType.PERCENTAGE },
      borders: { top: LINE, bottom: LINE, left: LINE, right: LINE, insideHorizontal: LINE, insideVertical: LINE },
      rows: [
        new TableRow({
          cantSplit: true,
          height: { value: 8100, rule: HeightRule.EXACT },
          children: [new TableCell({
            width: { size: 100, type: WidthType.PERCENTAGE },
            verticalAlign: VerticalAlign.TOP,
            margins: { top: 200, bottom: 200, left: 200, right: 200 },
            children: [cellP("评" + pad + pad + "语", AlignmentType.CENTER)],
          })],
        }),
        new TableRow({
          cantSplit: true,
          height: { value: 4000, rule: HeightRule.EXACT },
          children: [
            new TableCell({
              width: { size: 42, type: WidthType.PERCENTAGE },
              verticalAlign: VerticalAlign.TOP,
              margins: { top: 160, bottom: 160, left: 160, right: 160 },
              children: [
                cellP("成绩：＿＿＿＿＿＿"),
                cellP("指导教师（签字）：＿＿＿＿", AlignmentType.LEFT, { before: 1500 }),
                cellP("2026 年" + pad + "月" + pad + "日", AlignmentType.CENTER, { before: 120 }),
              ],
            }),
            new TableCell({
              width: { size: 58, type: WidthType.PERCENTAGE },
              verticalAlign: VerticalAlign.TOP,
              margins: { top: 160, bottom: 160, left: 160, right: 160 },
              children: [
                cellP("学院意见："),
                cellP("主管院长（签字）：＿＿＿＿", AlignmentType.LEFT, { before: 1900 }),
                cellP("2026 年" + pad + "月" + pad + "日", AlignmentType.CENTER, { before: 120 }),
              ],
            }),
          ],
        }),
      ],
    }),
  ];
}

/* ---------- 第三节：摘要 ---------- */
function buildAbstractCN() {
  return [
    h1("摘  要"),
    p("随着设施农业与物联网技术的快速发展，温室大棚对分区、按需灌溉的要求不断提高。传统人工灌溉依赖经验判断，存在浇水不及时、用水效率低、劳动强度大等问题；同时，部分大棚地处无互联网覆盖的环境，依赖云平台的远程灌溉方案难以直接应用。设计一套不依赖路由器与互联网、兼顾本地操作与近场无线控制的灌溉控制系统，对设施数字农业具有现实意义。"),
    p("本课程设计采用STM32F103C8T6与ESP32-C3双控制器架构：STM32作为核心控制层，负责OLED菜单显示、三键人机交互与28BYJ-48步进电机的四相八拍驱动；ESP32-C3作为无线交互层，负责Wi-Fi热点建立、控制网页与请求转发。两板之间通过USART串口连接，并采用自定义通信协议实现帧同步、CRC16校验、会话握手、命令序号、应答确认、超时重发与最近八条请求去重，保证控制指令在板间传输的可靠性。系统通过主循环任务化调度实现电机换相、菜单刷新与通信处理的非阻塞并行运行。"),
    p("测试结果表明：系统实现了本地菜单与手机网页两条通道对电机正转、反转、暂停、继续、停止五种操作的可靠控制；实际联调中九次手机操作均获得STM32应答确认，电机软件状态与步数回报一致，暂停时步数保持、继续后恢复累计、停止后相输出关闭。系统为后续闸门行程标定、限位保护、水位检测与自动灌溉闭环控制奠定了基础。"),
    new Paragraph({
      alignment: AlignmentType.JUSTIFIED,
      spacing: { before: 240, line: 360 },
      children: [
        new TextRun({ text: "关键词：", bold: true, size: 24, color: "000000", font: FONT_HEAD }),
        new TextRun({ text: "大棚灌溉；STM32；ESP32；步进电机；串口通信协议", size: 24, color: "000000", font: FONT_BODY }),
      ],
    }),
  ];
}

/* ---------- 第四节：英文摘要 ---------- */
function buildAbstractEN() {
  const en = (text, opts) => new Paragraph({
    alignment: AlignmentType.JUSTIFIED,
    spacing: { line: 360, before: opts && opts.before ? opts.before : 0 },
    children: [new TextRun({ text, size: 24, color: "000000", font: { ascii: "Times New Roman", eastAsia: "SimSun" } })],
  });
  return [
    h1("Abstract"),
    en("With the rapid development of protected agriculture and Internet of Things technology, greenhouse production demands increasingly precise zoning and on-demand irrigation. Traditional manual irrigation relies on personal experience and often suffers from untimely watering, low water-use efficiency and high labor intensity. Moreover, some greenhouses are located where Internet coverage is unavailable, making cloud-based remote irrigation systems difficult to apply. Therefore, an irrigation control system that works without routers or the Internet while supporting both local operation and short-range wireless control is of practical significance."),
    en("This course project adopts a dual-controller architecture based on the STM32F103C8T6 and the ESP32-C3. The STM32 serves as the core control layer, responsible for the OLED menu, three-key interaction and the four-phase eight-beat driving of a 28BYJ-48 stepper motor, while the ESP32-C3 serves as the wireless interaction layer, providing a Wi-Fi access point, a control web page and request forwarding. The two boards communicate over USART using a custom protocol featuring frame synchronization, CRC16 verification, session handshaking, command sequence numbers, acknowledgement, timeout retransmission and de-duplication of the latest eight requests, which guarantees reliable delivery of control commands. Non-blocking cooperative scheduling in the main loop allows motor commutation, menu refreshing and communication handling to run concurrently."),
    en("Test results show that the system achieves reliable control of five motor operations, namely forward, reverse, pause, resume and stop, through both the local menu and the mobile web page. In field testing, nine operations initiated from a mobile phone all received acknowledgements from the STM32; the reported motor state and step count remained consistent, with the step count held during pause, resumed afterwards and the phase output switched off upon stop. The system lays a solid foundation for subsequent work including gate travel calibration, limit protection, water-level detection and closed-loop automatic irrigation."),
    new Paragraph({
      alignment: AlignmentType.JUSTIFIED,
      spacing: { before: 240, line: 360 },
      children: [
        new TextRun({ text: "Keywords: ", bold: true, size: 24, color: "000000", font: { ascii: "Times New Roman", eastAsia: "SimSun" } }),
        new TextRun({ text: "greenhouse irrigation; STM32; ESP32; stepper motor; serial communication protocol", size: 24, color: "000000", font: { ascii: "Times New Roman", eastAsia: "SimSun" } }),
      ],
    }),
  ];
}

/* ---------- 第五节：目录 ---------- */
function buildTOC() {
  return [
    new Paragraph({
      alignment: AlignmentType.CENTER,
      spacing: { before: 240, after: 360, line: 360 },
      children: [new TextRun({ text: "目  录", bold: true, size: 32, color: "000000", font: FONT_HEAD })],
    }),
    new TableOfContents("目录", { hyperlink: true, headingStyleRange: "1-3" }),
    new Paragraph({
      spacing: { before: 200, line: 240 },
      children: [new TextRun({
        text: "注：本目录由域代码生成，正文修改后请在目录上单击右键并选择\u201c更新域\u201d以刷新页码。",
        italics: true, size: 18, color: "888888", font: FONT_BODY,
      })],
    }),
  ];
}

/* ---------- 第1章 绪论 ---------- */
function ch1() {
  return [
    h1("第1章  绪论"),
    h2("1.1 课程设计背景"),
    p("设施农业是现代农业生产的重要组成方式，温室大棚通过人为调控温度、水分等环境因子实现反季节与高附加值生产。在众多环境要素中，灌溉直接影响作物的生长状态与水资源的利用效率。目前中小型大棚的灌溉仍普遍依赖人工经验：操作者需要逐区开启或关闭水路闸门，浇水时机与水量难以精准把握，容易出现漏浇、过浇与水资源浪费等问题。"),
    p("从物联网工程专业的知识体系来看，一个完整的灌溉控制问题恰好覆盖了感知、控制、执行与交互四个层面：水路通断依赖执行机构，操作决策依赖控制器与传感信息，而人机交互既包括现场的按键与显示，也包括远程的无线访问。将这四个层面组织成一个协同工作的整体，是本课程设计的主要工程挑战。"),
    p("此外，实际部署环境必须纳入设计约束。许多大棚位于城郊或田间，没有稳定的路由器与互联网覆盖，依赖云平台的方案无法保证可用性。因此，本课程设计选择\u201c本地可操作、近场可控制\u201d的技术路线：系统自带无线接入点，手机直连即可控制；现场断网或无手机时，OLED菜单与按键仍可完成全部操作。原型以30×30厘米沙盘为对象，通过步进电机牵引闸门实现水道通断，为后续自动灌溉闭环研究提供控制基础。"),
    h2("1.2 课程设计目的"),
    p("本课程设计旨在通过一个完整的嵌入式系统项目，将分散于各门课程中的知识串联为工程能力，具体目标包括以下五个方面："),
    pNum("1．掌握STM32单片机开发流程。", "熟悉Keil集成开发环境、标准外设库的工程组织方式，掌握GPIO、USART、SysTick定时器等外设的配置与使用方法。"),
    pNum("2．掌握ESP32无线开发方法。", "在Arduino框架下完成Wi-Fi软接入点配置、HTTP服务器搭建与网页前后端交互设计，理解无路由器环境下的局域网控制方案。"),
    pNum("3．理解步进电机工作原理并实现驱动控制。", "掌握四相八拍换相时序、达林顿阵列驱动电路以及启动、暂停、继续、停止等运动状态的软件管理。"),
    pNum("4．设计并实现可靠的板间通信协议。", "在通用串口之上构建包含校验、应答、重发与去重机制的自定义协议，理解嵌入式系统中通信可靠性问题的成因与对策。"),
    pNum("5．建立完整的工程开发流程。", "经历需求分析、方案选型、模块设计、编码实现、联合调试与文档撰写全过程，培养规范化的开发习惯与团队协作能力。"),
    h2("1.3 研究目标"),
    h3("1.3.1 核心功能目标"),
    bullet("本地控制：", "通过OLED四行菜单与三个独立按键完成电机正转、反转、暂停、继续、停止全部五种操作，并实时查看电机状态与软件步数。"),
    bullet("无线控制：", "手机直连ESP32热点后通过网页完成同样的五种操作，页面实时显示连接状态、STM32应答结果与电机软件状态。"),
    bullet("可靠通信：", "板间链路具备CRC16校验、会话握手、应答确认、500毫秒超时重发（至多三次）与最近八条请求去重能力。"),
    bullet("状态同步：", "STM32每秒主动上报电机状态，网页、OLED与串口查询共用同一电机状态源，避免多端状态不一致。"),
    h3("1.3.2 性能与体验目标"),
    bullet("运动性能：", "电机换相间隔4毫秒，单次行程2048个半步，理想情况下输出轴约转半圈、耗时约8.2秒。"),
    bullet("操作反馈：", "网页请求后依次给出\u201c已排队、等待确认、STM32已确认、STM32拒绝、结果未确认\u201d等明确反馈，HTTP接收排队不与执行结果混淆。"),
    bullet("并发体验：", "电机运行期间按键、菜单、OLED刷新与串口通信均不阻塞，停止指令可随时下达。"),
    h3("1.3.3 工程规范与进阶目标"),
    bullet("模块化设计：", "STM32端按电机、菜单、通信、链路、显示、按键划分模块；ESP32端按网络、网页、排队、链路划分模块，接口清晰、职责单一。"),
    bullet("文档化：", "通信协议以V2版本独立成文，接线、物料、调试过程均有对应记录，保证方案可追溯。"),
    bullet("进阶目标：", "在控制链路打通的基础上，逐步完成闸门行程标定、限位保护、水位检测接入与自动灌溉闭环控制。"),
    p("需要说明的是，当前系统的电机行程为固定测试值，软件步数尚不能解释为闸门实际位置；机械装配、行程标定、限位与水位闭环属于下一阶段工作。本报告中的功能验证均以已实测通过的控制链路为边界。"),
  ];
}

/* ---------- 第2章 选题方案 ---------- */
function ch2() {
  return [
    h1("第2章  选题方案"),
    h2("2.1 系统总体设计方案"),
    p("系统采用STM32与ESP32-C3双控制器架构。手机浏览器通过Wi-Fi连接ESP32建立的软接入点，控制网页发出的HTTP请求由ESP32接收排队后，经串口协议转发给STM32；STM32校验会话与重复请求后调用电机控制函数，并将应答与电机状态回报给ESP32；本地按键与OLED菜单则直接驱动同一电机模块。总体链路如下："),
    p("手机浏览器 ── Wi-Fi/HTTP ── ESP32-C3（热点、网页、排队转发）── USART串口/自定义协议V2 ── STM32F103C8T6（菜单、协议处理、电机驱动）── ULN2003 ── 28BYJ-48步进电机。", { after: 80 }),
    p("采用双控制器架构基于以下三点考虑。其一，Wi-Fi协议栈与HTTP处理对内存和时延的要求与电机毫秒级换相控制差异较大，分离部署可避免无线任务挤占实时任务；其二，本地控制与远程控制共用同一电机模块，任何时刻只存在一个电机状态源，杜绝多端状态不一致；其三，当ESP32重启或失联时，STM32本地功能不受影响，故障范围被限制在无线交互层。"),
    caption("表2-1 系统功能模块划分与职责"),
    threeLineTable(
      ["模块", "所在载体", "主要职责"],
      [
        ["Menu菜单模块", "STM32", "三键导航、页面组织、菜单动作分发"],
        ["Motor电机模块", "STM32", "四相八拍换相、状态机管理、软件步数统计"],
        ["Communication通信模块", "STM32", "会话管理、重复请求识别、命令执行与应答"],
        ["Esp32Link链路模块", "STM32", "USART3中断收发与字节缓冲"],
        ["OLED/Key显示与按键", "STM32", "软件I2C显示驱动、按键扫描"],
        ["Network网络模块", "ESP32", "软接入点建立与无线参数日志"],
        ["WebControl控制模块", "ESP32", "HTTP解析、参数校验、操作排队"],
        ["Communication通信模块", "ESP32", "握手、ACK匹配、超时重发、状态缓存"],
        ["Stm32Link链路模块", "ESP32", "UART1字节与整帧发送"],
        ["WebPage网页模块", "ESP32", "离线HTML/CSS/JavaScript控制页面"],
      ],
      [30, 18, 52]
    ),
    h2("2.2 技术选型与开发环境"),
    h3("2.2.1 控制器与无线方案选型"),
    p("STM32F103C8T6基于ARM Cortex-M3内核，主频72MHz，内置64KB Flash与20KB SRAM，外设资源包括多个USART、GPIO端口与SysTick定时器，配合标准外设库资料成熟、开发门槛低，满足菜单、协议与电机驱动的实时性要求，故选作核心控制层。ESP32-C3采用RISC-V单核处理器，集成Wi-Fi能力，SuperMini封装尺寸小、支持USB直连烧录，Arduino框架生态完善，适合快速搭建无线交互层。两板间仅以UART与共地连接，物理接口简单，故障边界清晰。"),
    h3("2.2.2 执行器方案论证与电机选型"),
    p("闸门牵引机构对执行器的要求是：低速运动、可以精确控制行程与方向、供电电压安全。围绕上述要求对常见微型执行器进行对比论证，结果如表2-2所示。"),
    caption("表2-2 执行器方案对比"),
    threeLineTable(
      ["方案", "特点分析", "结论"],
      [
        ["普通直流电机", "转速高、低速难控制，无位置反馈，需另配调速与限位方案", "放弃"],
        ["PWM低压调速直流电机", "低占空比下启动困难，转速稳定性差", "放弃"],
        ["舵机", "内部控制闭环，旋转角度受限，难以满足绳索牵引行程", "未采用"],
        ["直流减速电机", "转速降低但行程控制仍需附加编码器或限位", "备选"],
        ["28BYJ-48步进电机", "四相八拍开环步进，方向、速度与相对行程均可软件控制，5V供电安全，配ULN2003驱动成本低", "选用"],
      ],
      [22, 56, 22]
    ),
    p("28BYJ-48内部齿轮减速比约1:64，输出轴每半步对应细小的转角，通过累计半步数量即可实现开环行程控制，与本项目以软件步数管理行程的思路一致。其缺点是扭矩有限且存在失步可能，因此软件步数不作为机械位置的精确度量，后续仍需限位开关与行程标定配合。ULN2003达林顿阵列负责放大STM32GPIO的驱动电流并隔离感性负载，IN1至IN4对应电机四相。"),
    h3("2.2.3 开发与调试环境"),
    caption("表2-3 开发与调试环境"),
    threeLineTable(
      ["类别", "环境与版本", "用途"],
      [
        ["STM32开发", "Keil uVision5 + ARMCC 5.06 + 标准外设库", "工程编译，输出0错误0警告"],
        ["STM32烧录", "ST-Link SWD（SWDIO=PA13，SWCLK=PA14）", "固件下载与调试"],
        ["ESP32开发", "Arduino IDE 2.3.11 + ESP32支持包4.0.0", "工程编译与串口日志"],
        ["ESP32烧录", "Type-C数据线，USB CDC On Boot启用", "固件下载，联调端口COM5"],
        ["联调记录", "ESP32串口日志保存", "通信应答与状态留存分析"],
      ],
      [20, 45, 35]
    ),
    h2("2.3 系统硬件组成与电路连接"),
    p("系统硬件由两块控制器、显示交互器件、电机驱动与执行器件构成，全部物料均已在实测控制链路中使用，如表2-4所示。"),
    caption("表2-4 主要硬件清单"),
    threeLineTable(
      ["器件", "数量", "用途"],
      [
        ["STM32F103C8T6开发板", "1", "本地菜单、USART3通信、电机控制"],
        ["ESP32-C3 SuperMini", "1", "Wi-Fi热点、手机网页、UART1通信"],
        ["28BYJ-48步进电机（5V）", "1", "闸门牵引执行机构"],
        ["ULN2003驱动板", "1", "放大驱动电流，IN1至IN4接四相"],
        ["I2C接口OLED显示屏", "1", "四行文本菜单与状态显示"],
        ["独立按键", "3", "切换、确认、返回"],
        ["ST-Link调试器", "1", "STM32的SWD下载与调试"],
        ["Type-C数据线", "1", "ESP32烧录与日志（纯充电线不可用）"],
        ["面包板、杜邦线、电源", "若干", "电路搭建，两板与驱动板共地"],
      ],
      [34, 12, 54]
    ),
    p("电路连接遵循\u201c信号分区、电源独立、全部共地\u201d原则：电机驱动板由5V电源单独供电，禁止从GPIO或3.3V引脚取电；OLED与按键使用3.3V逻辑；两板串口线交叉连接。主要连接关系如表2-5所示。"),
    caption("表2-5 系统主要接线表"),
    threeLineTable(
      ["连接对象", "信号端", "STM32端", "说明"],
      [
        ["OLED显示", "SCL / SDA", "PB8 / PB9", "软件I2C时钟与数据"],
        ["切换按键", "按键一端", "PB13", "内部下拉，另一端接3.3V"],
        ["确认按键", "按键一端", "PB15", "内部下拉，另一端接3.3V"],
        ["返回按键", "按键一端", "PA9", "内部下拉，另一端接3.3V"],
        ["板间通信", "GPIO5（UART1 RX）", "PB10（USART3 TX）", "STM32发往ESP32"],
        ["板间通信", "GPIO6（UART1 TX）", "PB11（USART3 RX）", "ESP32发往STM32"],
        ["电机驱动", "IN1～IN4", "PA4～PA7", "四相控制信号"],
        ["电机供电", "驱动板电源+/−", "5V电源 / GND", "电机独立5V供电"],
        ["程序烧录", "SWDIO / SWCLK", "PA13 / PA14", "ST-Link下载调试"],
      ],
      [18, 27, 27, 28]
    ),
    p("需要注意三点：其一，ESP32的GPIO5、GPIO6是引脚编号而非电压等级，两板串口均为3.3V逻辑；其二，PA4至PA7为电机专用引脚，PB10、PB11为硬件串口引脚，早期方案中PA2、PA3的USART2接法与PB12、PB14接法均已停用，接线时须以当前程序初始化为准；其三，ESP32由USB供电时应断开面包板上额外的5V输入线，避免两组电源输出直接并联。"),
  ];
}

/* ---------- 第3章 功能模块设计与实现 ---------- */
function ch3() {
  return [
    h1("第3章  功能模块设计与实现"),
    h2("3.1 系统软件架构概述"),
    p("STM32端采用协作式非阻塞主循环：main函数完成外设初始化后循环调用按键扫描、菜单处理、通信任务与电机任务，OLED刷新穿插其间。由于所有任务都不包含长延时，任意时刻新到达的停止或查询请求都能得到及时处理。ESP32端同样采用循环调度，依次处理网络事件、HTTP请求、串口收发与状态刷新。"),
    p("软件设计坚持\u201c单一状态源\u201d原则：电机状态与软件步数由STM32的Motor模块唯一维护，OLED显示、串口查询应答与网页状态接口都从该模块读取或由其上报，从根本上避免了多端各自维护状态副本导致的不一致。"),
    h2("3.2 OLED显示与人机交互模块"),
    h3("3.2.1 OLED显示驱动"),
    p("显示屏为0.96英寸OLED，控制芯片SSD1306，使用PB8、PB9构成软件I2C接口。驱动层封装清屏、光标定位与字符串输出等基础操作，向上提供四行文本界面的绘制能力。刷新由主循环统一调度，与电机换相互不阻塞。"),
    h3("3.2.2 独立按键输入"),
    p("三个独立按键分别连接PB13（切换）、PB15（确认）与PA9（返回），GPIO配置为内部下拉，按键另一端接3.3V，按下时读高电平。扫描流程包含电平确认与短延时去抖。返回键仅执行菜单返回，不停止电机，以避免误触中断灌溉动作。"),
    h3("3.2.3 多级菜单设计"),
    p("菜单以状态机方式组织，通过切换键在同级页面间移动、确认键进入子菜单或执行动作、返回键回到上一级。电机控制入口集中在4.Actions页面，包含Motor Forward、Motor Reverse、Motor Stop、Motor Pause、Motor Resume五个动作；5.Tests页面下的UART Link状态页显示ESP32在线状态与查询计数，用于联调时快速判断链路是否正常。"),
    p("菜单动作层面明确了两种边界情况的处理：电机正在运行时再次下达启动命令会被拒绝；电机处于暂停状态时下达新的启动命令允许执行，但步数从零重新累计。"),
    h3("3.2.4 运行状态显示"),
    p("OLED实时显示电机当前状态与软件步数。软件步数是电机模块的内部计数，反映换相次数，不能等同于机械转角或闸门位置；界面上据此仅将其作为运动过程的参考量。"),
    h2("3.3 步进电机控制模块"),
    h3("3.3.1 四相八拍驱动原理"),
    p("28BYJ-48为四相步进电机，内部减速齿轮比约1:64。驱动采用四相八拍半步序列，通电状态依次为A、AB、B、BC、C、CD、D、DA，对应控制字1、3、2、6、4、12、8、9。正转时相序索引递增，反转时递减（等价于加7模8）。ULN2003达林顿阵列将GPIO信号放大后驱动绕组，四相引脚PA4至PA7通过BSRR寄存器一次写入，避免影响同端口其他引脚。"),
    h3("3.3.2 非阻塞式运动控制"),
    p("电机换相由Motor_Task函数完成，主循环每个周期调用一次：仅当电机处于运行状态且距上次换相不小于4毫秒时才执行一步。该设计包含两个关键取舍：其一，主循环无需为电机等待，按键、菜单、通信始终可响应；其二，当显示刷新等原因拖慢循环时，电机只是延后下一步，不做集中补发，保证相邻换相间隔不小于4毫秒。时基由SysTick毫秒计数提供。"),
    h3("3.3.3 电机运行状态机"),
    p("电机具有停止、运行、暂停三种状态，五种操作对应的状态迁移如表3-1所示。启动命令仅在运行态被拒绝并返回忙结果；暂停保持当前相通电以维持扭矩；继续从剩余步数恢复累计；停止与行程走完两种情况均关闭相输出以减少绕组发热，同时保留步数供屏幕查看，下一次启动时清零。当前每次行程固定2048个半步，为联调测试值，并非闸门行程标定结果。"),
    caption("表3-1 电机操作与状态迁移"),
    threeLineTable(
      ["操作", "停止态", "运行态", "暂停态"],
      [
        ["正转/反转", "从零开始运行", "拒绝（忙）", "清零重新运行"],
        ["暂停", "不允许（状态不符）", "保持相通电", "不允许（状态不符）"],
        ["继续", "不允许（状态不符）", "不允许（状态不符）", "恢复运行"],
        ["停止", "无动作", "关闭相输出", "关闭相输出"],
      ],
      [22, 26, 26, 26]
    ),
    h2("3.4 无线网络与移动端交互模块"),
    h3("3.4.1 ESP32无线接入点"),
    p("ESP32工作于软接入点模式，热点名称Greenhouse，工作在2.4GHz信道1、非隐藏，最多允许4个客户端同时接入。开发测试密码为Greenhouse123，正式部署时可修改。ESP32-C3 SuperMini板载天线条件下发射功率被限制为8.5dBm，实测该功率下热点仍可被手机扫描并稳定连接，相关参数已记录在无线日志中。手机连接后浏览器访问192.168.4.1即可打开控制页，系统不提供互联网访问，手机提示无网络时应选择保持连接。"),
    h3("3.4.2 Web服务器设计"),
    p("HTTP接口共三个：GET /返回控制页面；GET /api/status返回STM32在线状态、电机状态、软件步数、控制就绪标志与最近命令的编号、状态及结果；POST /api/action接收控制请求，表单必须携带controlVersion=2字段与action字段（取forward、reverse、pause、resume、stop之一）。版本字段用于阻断旧演示页面直接触发实际动作，保证网页与固件能力一致。无线参数日志头文件单独命名，以避开框架内置Network.h的同名冲突。"),
    h3("3.4.3 手机控制页面"),
    p("控制页面为离线单页应用，HTML、CSS与JavaScript全部内置于固件，不依赖外部资源。页面分为连接状态区、操作按钮区与结果反馈区：连接状态区显示\u201c在线·控制就绪\u201d等链路状态；操作区提供五个电机操作按钮；结果区按\u201c已排队、等待确认、STM32已确认、STM32拒绝、结果未确认\u201d五级反馈展示命令流转，明确区分ESP32接收与STM32执行两个阶段。页面刷新不会重发任何操作。"),
    h3("3.4.4 状态刷新与结果反馈"),
    p("网页周期性轮询/api/status刷新界面。命令状态commandState的定义如表3-2所示。HTTP 202仅表示ESP32已接收排队；只有commandState为2才表示收到了匹配的STM32成功应答。当动作等待超时未能确认时，页面显示结果未确认，而不是断言动作未执行，与协议层的重发机制保持语义一致。停止操作具有取代性：当有动作仍在等待确认时，新的停止请求会取代它，旧请求不再重发。"),
    caption("表3-2 网页命令状态定义"),
    threeLineTable(
      ["取值", "含义"],
      [
        ["0", "无操作"],
        ["1", "等待STM32确认"],
        ["2", "STM32已确认（收到匹配ACK）"],
        ["3", "STM32已拒绝"],
        ["4", "结果未确认（超时，不能断言未执行）"],
      ],
      [18, 82]
    ),
    h2("3.5 双控制器通信模块"),
    h3("3.5.1 USART串口物理层"),
    p("两板通过UART直连：STM32侧使用USART3，发送PB10、接收PB11；ESP32侧使用UART1，接收GPIO5、发送GPIO6；参数115200bps、8位数据、无校验、1位停止，电平3.3V，两板共地。早期方案中PA2、PA3的USART2接法已停用。STM32侧采用中断接收与缓冲队列，主循环批量取字节解析，接收异常时复位解析状态并丢弃残余字节。"),
    h3("3.5.2 自定义帧结构与协议命令"),
    p("协议V2的帧结构为：帧头AA 55、长度LEN、命令CMD、序号SEQ、负载PAYLOAD与CRC16校验。LEN表示负载字节数（0至32），整帧最大39字节；CRC16采用CCITT-FALSE参数（初值FFFF、多项式1021、不反射、无末尾异或），覆盖LEN至PAYLOAD字段，低字节先发；帧内超过100毫秒未接收完整则丢弃。全部会话号与步数按高字节先发。协议命令集如表3-3所示。"),
    caption("表3-3 协议V2命令集"),
    threeLineTable(
      ["命令", "含义", "负载内容"],
      [
        ["01", "会话握手", "4字节ESP32启动会话号（非零）"],
        ["13", "查询", "空"],
        ["20", "电机动作", "4字节会话号、1字节动作码"],
        ["81", "应答", "原请求序号、结果码、4字节当前会话号"],
        ["83", "电机软件状态", "状态、步数高字节、步数低字节、4字节当前会话号"],
      ],
      [14, 26, 60]
    ),
    p("动作码1至5依次对应正转、反转、暂停、继续、停止。结果码0至6依次表示已调用控制函数、不支持、长度错误、正在运行、当前状态不允许、需要握手、序号冲突。"),
    h3("3.5.3 应答与超时重发"),
    p("ESP32对每个请求使用递增的8位序号，发出后500毫秒内未收到匹配ACK则重发原帧，至多重发3次。STM32应答帧携带原请求序号、执行结果码与当前会话号，执行请求后立即上报一次电机状态，使网页能够及时反映最新状态。"),
    h3("3.5.4 重复请求识别与处理"),
    p("重发机制带来一个典型问题：若STM32已执行某动作但其应答在途中丢失，ESP32重发的同一请求会导致电机重复执行。本设计的对策是在STM32侧维护最近8条有效请求（含查询）的缓存，记录每条的序号、命令、动作与原结果；再次收到同会话同序号的重复请求时，直接重发原应答与当前状态而不再次调用电机。若序号相同但命令内容不同，判定为序号冲突并拒绝。缓存只在新会话握手时清空，同一会话内的握手重发与心跳不清空缓存，防止缓存失效后旧请求被二次执行。"),
    h3("3.5.5 会话管理与状态同步"),
    p("ESP32每次启动生成新的非零会话号，并先握手再开放网页控制；STM32收到新会话握手后更新会话号并清空重复请求缓存。若STM32状态帧中报告的会话号与ESP32当前会话不符，说明对端发生过重启，ESP32立即取消未确认的动作、在页面标记结果未确认并重新握手，绝不跨重启重放旧动作。状态同步方面，STM32每秒主动上报一次电机状态，执行请求后立即追加一次；ESP32每2秒查询一次。连续10秒未收到对端有效消息仅将链路标记为失联并更新提示，不改变STM32正在执行的本地动作。"),
    h2("3.6 系统集成与功能验证"),
    h3("3.6.1 系统集成与联调过程"),
    p("系统集成按链路分段推进：先验证两板串口透传与字节到达，再打通会话握手与查询应答，随后接入电机动作命令，最后接入手机网页并开展整机联调。联调环境为面包板搭建的实际电路，ESP32通过COM5输出运行日志，热点参数与通信应答均以日志形式留存。集成期间依据日志定位并解决过热点可连性与低发射功率等问题。"),
    h3("3.6.2 功能验证"),
    p("正常操作场景的验证以日志与实物观察为依据：一轮完整的手机控制捕获9个请求，覆盖正转、反转、暂停、继续、停止全部五种动作，均收到STM32结果码0的应答；暂停期间步数保持不变（如第7次操作在537步暂停后状态保持），停止后相输出关闭且步数保留，再次正转时步数从零重新累计并持续增长，与设计逻辑完全一致。功能验证汇总如表3-4所示。"),
    caption("表3-4 功能验证汇总"),
    threeLineTable(
      ["功能项", "验证方式", "结果"],
      [
        ["OLED本地菜单显示", "实物操作观察", "通过"],
        ["三键菜单电机控制（5种操作）", "实物操作观察", "通过"],
        ["Wi-Fi热点建立与手机接入", "无线扫描与连接测试", "通过"],
        ["手机网页电机控制（5种操作）", "整机联调，9次操作全部ACK", "通过"],
        ["板间校验、应答与状态回报", "串口日志分析", "通过"],
        ["重发去重与会话恢复", "代码实现与正常会话验证", "已实现，故障场景待测"],
        ["闸门行程标定与限位保护", "—", "待实现"],
        ["水位检测与自动灌溉", "—", "待实现"],
      ],
      [40, 36, 24]
    ),
    h3("3.6.3 运行效果与边界说明"),
    p("系统当前验证边界为：正常操作场景实测通过；断线、复位、错误帧与丢ACK重发等故障场景尚未单独实测；软件步数不能证明机械转动、位置或没有丢步，机械运动以实物观察为准。上述边界在文档与界面提示中均有明确声明，避免将软件状态误读为机械结果。"),
  ];
}

/* ---------- 第4章 设计总结与展望 ---------- */
function ch4() {
  return [
    h1("第4章  设计总结与展望"),
    h2("4.1 课程设计成果总结"),
    p("本课程设计完成了从方案论证到整机联调的完整流程，取得的成果包括：一是建成STM32与ESP32双控制器系统，本地菜单与手机网页两条通道均可可靠控制电机五种操作；二是实现包含CRC16校验、会话握手、应答确认、超时重发与重复请求去重的自定义串口协议V2，为指令传输提供了工程化的可靠性保障；三是建立非阻塞任务化软件框架，使电机换相、菜单交互与通信处理稳定并存；四是形成了一套与代码同步的设计文档、接线表与联调日志，功能边界有据可查。"),
    h2("4.2 关键技术问题与解决方案"),
    pNum("（1）电机运行阻塞系统交互的问题。", "若在电机换相中使用延时循环，运行期间按键、菜单与停止指令全部失效。解决方案是将电机抽象为周期任务，主循环按4毫秒节拍驱动换相，配合暂停、继续与停止的状态管理，实现运动与交互并行。"),
    pNum("（2）应答丢失引发重复执行的问题。", "超时重发与去重机制必须成对出现，否则应答丢失时同一指令会被执行两次。解决方案是在STM32缓存最近8条请求的原结果，重发只补发应答；序号冲突直接拒绝；缓存仅随新会话握手清空。"),
    pNum("（3）设备重启后会话错位的问题。", "任一板重启都会使旧会话失效。解决方案是ESP32启动即生成新会话号并先握手后控制，STM32发现状态帧会话号不符时取消未确认动作并重新握手，保证不跨重启重放旧动作。"),
    pNum("（4）低发射功率下热点可连性问题。", "所用ESP32-C3 SuperMini发射功率限制在8.5dBm，理论覆盖有限。实测该条件下热点仍可被手机扫描并稳定操作，据此将无线参数写入日志，形成可复核的结论而非主观判断。"),
    pNum("（5）ST-Link目标连接异常问题。", "调试中曾出现ST-Link使用5V供电时目标连接失败，改用3.3V后恢复。该现象已如实记录为特定环境下的观察结论，并据此规范了供电接线，避免两组电源并联。"),
    h2("4.3 学习收获与经验教训"),
    h3("4.3.1 技术能力提升"),
    p("通过本课题，系统地掌握了STM32标准外设库开发与ESP32 Arduino框架开发两种嵌入式技术路线，理解了步进电机驱动、非阻塞调度、串口协议设计等核心技术的工程实现细节，具备了在无路由器环境下构建局域网控制系统的完整经验。"),
    h3("4.3.2 工程素养培养"),
    p("项目坚持文档与代码同步、结论与证据同步：协议独立成文，接线表随方案更新，联调以日志留证，功能边界明确声明。这种可追溯的工作方式在多轮方案迭代中避免了大量返工与误解。"),
    h3("4.3.3 重要经验教训"),
    p("一是方案停用必须显式归档，早期串口与电机接线方案曾因文档残留造成接线误解，此后所有停用方案均标注历史状态；二是软件状态不能替代实物测量，步数与页面提示只能证明软件行为，机械结果必须实物确认；三是故障路径需要专门设计测试，正常场景通过不等于系统健壮，断线与复位场景仍需补测。"),
    h2("4.4 未来改进方向"),
    bullet("机械装配与行程标定：", "完成单闸门机械装配，通过实测确定闸门全开全关的电机步数，将软件行程与物理位置对应。"),
    bullet("限位保护：", "接入开到位与关到位限位开关，形成行程硬边界，防止绳索牵引越程。"),
    bullet("水位检测与采集显示：", "确认已购水位模块的型号与输出接口，完成采集程序与OLED、网页两端的显示接入。"),
    bullet("自动灌溉闭环：", "以水位状态驱动闸门开关决策，结合迟滞阈值与浸泡等待策略，实现按需自动灌溉。"),
    bullet("多闸门与联网扩展：", "扩展多路电机驱动实现分区独立灌溉；增加路由器配网与互联网远程访问能力。"),
  ];
}

/* ---------- 第5章 心得体会 ---------- */
function ch5() {
  return [
    h1("第5章  心得体会"),
    p("这次课程设计是我第一次完整地主导一个双控制器嵌入式系统从想法到实物的全过程。项目立项时的想法很朴素：让大棚灌溉不再完全依赖人守在水路边上。真正动手后才发现，把手机、Wi-Fi、串口、电机、菜单这些环节串成一条可靠的链路，中间每一步都有工程细节需要权衡。"),
    p("印象最深的是通信可靠性的设计。最初以为串口发个字符就能控制电机，联调中逐渐意识到应答丢失、设备重启、重复请求都会让最简单的方案在真实环境里失效。围绕这些问题，我查阅资料并逐个实现了校验、握手、重发与去重机制，也真正理解了\u201c可靠性是设计出来的，不是碰运气\u201d这句话的分量。另一个收获是非阻塞编程思想：把电机换成周期任务后，系统才真正具备了同时响应多种事件的能力。"),
    p("项目也留下了遗憾。机械闸门的装配与水位闭环尚未完成，断线、复位等故障场景还没有系统测试。这些将是我后续继续完善的方向。感谢指导教师的悉心指导与同组成员的协作配合，这段从原理图、面包板到整机联调的经历，让我对嵌入式工程有了具体而扎实的体会。"),
  ];
}

/* ---------- 参考文献 ---------- */
function refs() {
  const items = [
    "[1] STMicroelectronics. RM0008 Reference Manual: STM32F101xx, STM32F102xx, STM32F103xx, STM32F105xx and STM32F107xx advanced Arm-based 32-bit MCUs[Z]. STMicroelectronics, 2021.",
    "[2] STMicroelectronics. STM32F103x8/xB Datasheet: medium-density performance line ARM-based 32-bit MCU[Z]. STMicroelectronics, 2015.",
    "[3] STMicroelectronics. UM0427 User Manual: STM32F10x standard peripheral library[Z]. STMicroelectronics, 2009.",
    "[4] Espressif Systems. ESP32-C3 Series Datasheet[Z]. Espressif Systems, 2023.",
    "[5] Espressif Systems. ESP32-C3 Technical Reference Manual[Z]. Espressif Systems, 2023.",
    "[6] Espressif Systems. Arduino core for the ESP32 documentation[EB/OL]. https://docs.espressif.com/projects/arduino-esp32/en/latest/.",
    "[7] Texas Instruments. ULN2003A Darlington Transistor Arrays Datasheet[Z]. Texas Instruments, 2015.",
    "[8] Solomon Systech. SSD1306 Preliminary Datasheet: 128×64 Dot Matrix OLED/PLED Segment/Common Driver with Controller[Z]. Solomon Systech, 2008.",
    "[9] 刘火良, 杨森. STM32库开发实战指南[M]. 北京: 机械工业出版社, 2013.",
    "[10] 王宜怀, 刘晓升, 王林, 等. 嵌入式技术基础与实践（第6版）: 基于STM32L431微控制器[M]. 北京: 清华大学出版社, 2021.",
    "[11] 谢希仁. 计算机网络（第8版）[M]. 北京: 电子工业出版社, 2021.",
    "[12] Tanenbaum A S, Wetherall D J. Computer Networks[M]. 5th ed. Boston: Pearson, 2010.",
  ];
  return [
    h1("参考文献"),
    ...items.map(t => new Paragraph({
      indent: { left: 420, hanging: 420 },
      spacing: { line: 360 },
      children: [new TextRun({ text: t, size: 21, color: "000000", font: FONT_BODY })],
    })),
  ];
}

/* ---------- 致谢 ---------- */
function thanks() {
  return [
    h1("致  谢"),
    p("本课程设计从选题、方案论证到整机联调，始终得到指导教师的悉心指导，在此谨向老师致以诚挚的谢意。感谢同组成员在硬件搭建、实物测试与资料整理中的密切配合，也感谢学院提供的实验环境与开发条件。项目推进过程中，家人与朋友给予了充分的理解与支持，一并表示衷心感谢。"),
  ];
}

/* ---------- 文档组装 ---------- */
const sectionBase = {
  page: { size: pgSize, margin: pgMargin },
};

const doc = new Document({
  creator: "课程设计小组",
  title: "基于STM32与ESP32的大棚灌溉控制系统设计与实现",
  styles: {
    default: {
      document: {
        run: { font: FONT_BODY, size: 24, color: "000000" },
        paragraph: { spacing: { line: 360 } },
      },
      heading1: {
        run: { font: FONT_HEAD, size: 32, bold: true, color: "000000" },
        paragraph: { alignment: AlignmentType.CENTER, spacing: { before: 240, after: 360, line: 360 } },
      },
      heading2: {
        run: { font: FONT_HEAD, size: 28, bold: true, color: "000000" },
        paragraph: { spacing: { before: 360, after: 200, line: 360 } },
      },
      heading3: {
        run: { font: FONT_HEAD, size: 24, bold: true, color: "000000" },
        paragraph: { spacing: { before: 240, after: 120, line: 360 } },
      },
    },
  },
  sections: [
    // S1 封面：无页眉页脚
    { properties: { ...sectionBase }, children: buildCover() },
    // S2 成绩评定表：无页眉页脚
    { properties: { ...sectionBase, type: SectionType.NEXT_PAGE }, children: buildAssessment() },
    // S3 摘要：罗马页码从I
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { start: 1, formatType: NumberFormat.UPPER_ROMAN } } },
      headers: { default: makeHeader("摘  要") },
      footers: { default: makeFooter() },
      children: buildAbstractCN(),
    },
    // S4 Abstract：罗马页码续
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.UPPER_ROMAN } } },
      headers: { default: makeHeader("Abstract") },
      footers: { default: makeFooter() },
      children: buildAbstractEN(),
    },
    // S5 目录：罗马页码续
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.UPPER_ROMAN } } },
      headers: { default: makeHeader("目  录") },
      footers: { default: makeFooter() },
      children: buildTOC(),
    },
    // S6 第1章：阿拉伯页码从1
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { start: 1, formatType: NumberFormat.DECIMAL } } },
      headers: { default: makeHeader("第1章  绪论") },
      footers: { default: makeFooter() },
      children: ch1(),
    },
    // S7 第2章
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.DECIMAL } } },
      headers: { default: makeHeader("第2章  选题方案") },
      footers: { default: makeFooter() },
      children: ch2(),
    },
    // S8 第3章
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.DECIMAL } } },
      headers: { default: makeHeader("第3章  功能模块设计与实现") },
      footers: { default: makeFooter() },
      children: ch3(),
    },
    // S9 第4章
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.DECIMAL } } },
      headers: { default: makeHeader("第4章  设计总结与展望") },
      footers: { default: makeFooter() },
      children: ch4(),
    },
    // S10 第5章
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.DECIMAL } } },
      headers: { default: makeHeader("第5章  心得体会") },
      footers: { default: makeFooter() },
      children: ch5(),
    },
    // S11 参考文献
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.DECIMAL } } },
      headers: { default: makeHeader("参考文献") },
      footers: { default: makeFooter() },
      children: refs(),
    },
    // S12 致谢
    {
      properties: { ...sectionBase, type: SectionType.NEXT_PAGE, page: { ...sectionBase.page, pageNumbers: { formatType: NumberFormat.DECIMAL } } },
      headers: { default: makeHeader("致  谢") },
      footers: { default: makeFooter() },
      children: thanks(),
    },
  ],
});

fs.mkdirSync(path.dirname(OUT), { recursive: true });
Packer.toBuffer(doc).then(buf => {
  fs.writeFileSync(OUT, buf);
  console.log("OK ->", OUT, buf.length, "bytes");
});
