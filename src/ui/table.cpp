#include "table.h"

#include "layout.h"
#include "search.h"
#include "theme.h"
#include "ui.h"

#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QItemSelection>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QStyleOptionHeader>

#include <algorithm>
#include <map>

namespace table {

namespace {

/// The first `count` cells of each row (the channel rows also hold IP and Porta).
data::Rows truncated(const data::Rows& rows, qsizetype count)
{
    data::Rows out;
    for (const QStringList& row : rows) {
        out.append(row.mid(0, count));
    }
    return out;
}

/// The theme's selected color under a selected cell, as the Rust app. Painted here: the Windows 11 style draws only a bar
/// and a frame, and ignores the background of the option.
void fillSelected(QPainter* painter, const QStyleOptionViewItem& option)
{
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(option.rect, ui::color(theme::palette().selected));
    }
}

/// Draw the cell of `index` without its text (background, selection) for a delegate that writes the text itself;
/// returns the text, the style option and the text color.
struct Background {
    QString text;
    QStyleOptionViewItem option;
    QColor color;
};

Background drawBackground(QPainter* painter, const QStyleOptionViewItem& option,
                          const std::function<void(QStyleOptionViewItem*)>& init)
{
    fillSelected(painter, option);
    Background b{.option = option};
    init(&b.option);
    b.text = b.option.text;
    b.option.text.clear();
    const QWidget* widget = option.widget;
    QStyle* style = widget ? widget->style() : nullptr;
    if (style) {
        style->drawControl(QStyle::CE_ItemViewItem, &b.option, painter, widget);
    }
    b.color = b.option.palette.color(QPalette::Text);
    return b;
}

} // namespace

DataTable::DataTable(const QStringList& headers, bool scroll, int rowHeight, bool sortable)
    : m_scroll(scroll)
{
    setItemDelegate(new FoundDelegate(this));
    // One cell at a time, as in the Rust app; Selecionar tudo still takes the whole table (selectAll below).
    setSelectionMode(QAbstractItemView::SingleSelection);
    // A click on any cell ends the marks of "Ir", as in the Rust app.
    connect(this, &QTableWidget::cellPressed, this, [this] { mark({}); });
    setColumnCount(int(headers.size()));
    setHorizontalHeader(new MathHeader(Qt::Horizontal, this));
    setHorizontalHeaderLabels(headers);
    setAlternatingRowColors(true);
    setShowGrid(false);
    setWordWrap(false);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    // No scroll bars, as in the Rust app: the wheel and the keys still scroll the rows.
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QHeaderView* header = horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Fixed);
    header->setSectionsClickable(true);
    header->setHighlightSections(false);
    if (sortable) {
        // Qt's header flips its sort indicator on a click; the rows are sorted from the data (sortBy). The rows stay
        // in the order of the data until a header is clicked.
        header->setSortIndicatorShown(true);
        header->setSortIndicator(-1, Qt::AscendingOrder);
        connect(header, &QHeaderView::sortIndicatorChanged, this, &DataTable::sortBy);
    }
    // The header is one row of the table, as in the Rust app.
    header->setFixedHeight(rowHeight);
    for (int c = 0; c < columnCount(); ++c) {
        if (headers[c].contains(u"ENG")) {
            horizontalHeaderItem(c)->setToolTip(ui::engTip);
        }
    }
    QHeaderView* vertical = verticalHeader();
    vertical->setMinimumSectionSize(rowHeight);
    vertical->setDefaultSectionSize(rowHeight);
    // No row numbers, as in the Rust app.
    vertical->setVisible(false);
    if (!scroll) {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
}

void DataTable::setRows(const data::Rows& rows, Alignment alignment, std::optional<qsizetype> boldRow)
{
    // Rows come and go (the "Atual" row): a selected row index would now point elsewhere.
    if (rows != m_rows) {
        clearSelection();
    }
    m_rows = rows;
    m_boldRow = boldRow;
    const auto cols = layout::columnWidths(headers(), rows);
    for (int c = 0; c < columnCount(); ++c) {
        const bool centered = alignment == Alignment::center || (alignment == Alignment::label && c > 0)
                              || (alignment == Alignment::kind && cols[c].align == data::Align::center);
        horizontalHeaderItem(c)->setTextAlignment((centered ? Qt::AlignHCenter : Qt::AlignLeft) | Qt::AlignVCenter);
    }
    refill();
}

QStringList DataTable::headers() const
{
    QStringList out;
    for (int c = 0; c < columnCount(); ++c) {
        out.append(horizontalHeaderItem(c)->text());
    }
    return out;
}

data::Rows DataTable::view()
{
    data::Rows rows;
    for (const qsizetype i : data::sorted(m_rows, m_sort)) {
        rows.append(m_rows[i]);
    }
    data::Rows found;
    for (const qsizetype i : search::matchingRows(rows, m_query)) {
        found.append(rows[i]);
    }
    return found;
}

QString DataTable::cellText(qsizetype row, qsizetype column) const
{
    return m_shown[row].value(column);
}

QString DataTable::rowTip(qsizetype) const
{
    return {};
}

int DataTable::markRoom(qsizetype) const
{
    return 0;
}

void DataTable::refill()
{
    m_shown = view();
    setRowCount(int(m_shown.size()));
    for (int r = 0; r < rowCount(); ++r) {
        const QString tip = rowTip(r);
        for (int c = 0; c < columnCount(); ++c) {
            auto* item = new QTableWidgetItem(cellText(r, c));
            item->setTextAlignment(horizontalHeaderItem(c)->textAlignment());
            if (!tip.isEmpty()) {
                item->setToolTip(tip);
            }
            if (m_boldRow == r) {
                QFont font = item->font();
                font.setBold(true);
                item->setFont(font);
            }
            setItem(r, c, item);
        }
    }
    // Marks of "Ir" found again in the new order, as the Rust app.
    mark(m_marked);
    fit();
}

void DataTable::sortBy(int column, Qt::SortOrder order)
{
    // Rows move: the selected row index would now point elsewhere, and so would the current one, which Enter opens in
    // the cable table. No column: the data order.
    m_sort = column >= 0 ? std::optional(data::Sort{column, order == Qt::DescendingOrder}) : std::nullopt;
    selectionModel()->clear();
    refill();
}

void DataTable::filter(const QString& text)
{
    m_query = text;
    m_marked.clear();
    clearSelection();
    refill();
}

void DataTable::mark(const QString& text)
{
    m_marked = text;
    m_found = search::matchingCells(truncated(m_shown, columnCount()), text);
    viewport()->update();
}

void DataTable::selectAll()
{
    // SingleSelection makes Qt's selectAll do nothing; the selection model still takes every cell.
    if (rowCount() && columnCount()) {
        const QItemSelection whole(model()->index(0, 0), model()->index(rowCount() - 1, columnCount() - 1));
        selectionModel()->select(whole, QItemSelectionModel::Select);
    }
}

void DataTable::fit()
{
    if (!m_scroll) {
        setFixedHeight(horizontalHeader()->height() + verticalHeader()->length() + 2 * frameWidth());
    }
    if (!columnCount()) {
        return;
    }
    const QStringList names = headers();
    // Every data row counts, not only the rows the search leaves: typing never moves the columns.
    const data::Rows rows = truncated(m_rows + m_shown, columnCount());
    std::vector<double> need;
    for (const layout::Col& col : layout::columnWidths(names, rows)) {
        need.push_back(col.width);
    }
    // Never less than the text as shown (marks included), measured in bold (headers, the "Atual" row), with the cell
    // padding on each side: wider fonts would cut it.
    QFont bold = font();
    bold.setBold(true);
    const QFontMetricsF metrics(bold);
    for (int c = 0; c < columnCount(); ++c) {
        double widest = metrics.horizontalAdvance(names[c]);
        for (int r = 0; r < rowCount(); ++r) {
            widest = std::max(widest, metrics.horizontalAdvance(cellText(r, c)));
        }
        for (const QStringList& row : rows) {
            widest = std::max(widest, metrics.horizontalAdvance(row.value(c)));
        }
        need[c] = std::max(need[c], widest + 2 * ui::cellPadding + 4);
        if (auto* swatch = dynamic_cast<SwatchDelegate*>(itemDelegateForColumn(c))) {
            const QFontMetricsF plain(font());
            double longest = 0;
            for (const QStringList& row : rows) {
                if (data::colorSwatch(row.value(c))) {
                    longest = std::max(longest, plain.horizontalAdvance(row.value(c)));
                }
            }
            swatch->block = SwatchDelegate::swatch + SwatchDelegate::gap + longest;
        }
        need[c] += markRoom(c);
    }
    const int total = viewport()->width();
    std::vector<int> widths;
    for (const double w : layout::fitWidths(need, total)) {
        widths.push_back(int(w));
    }
    // The rounding leftovers go to the last column, so the columns end at the border.
    int sum = 0;
    for (const int w : widths) {
        sum += w;
    }
    widths.back() += std::max(total - sum, 0);
    for (int c = 0; c < columnCount(); ++c) {
        setColumnWidth(c, widths[c]);
    }
}

void DataTable::resizeEvent(QResizeEvent* event)
{
    QTableWidget::resizeEvent(event);
    fit();
}

void DataTable::showEvent(QShowEvent* event)
{
    // The style sheet is applied when the window is shown: measure again with its font.
    QTableWidget::showEvent(event);
    fit();
}

ChannelTable::ChannelTable(const QStringList& headers)
    : DataTable(headers, true, ui::row14, true)
{
}

QString ChannelTable::cellText(qsizetype row, qsizetype column) const
{
    const QString text = DataTable::cellText(row, column);
    // "*" on the IEC 104 UTRs, explained by the note under the table (screen only, not copied).
    return column == 0 && data::channelAddress(shown()[row]) ? text + QChar(data::noteMark) : text;
}

QString ChannelTable::rowTip(qsizetype row) const
{
    const auto address = data::channelAddress(shown()[row]);
    return address ? data::channelTip(*address) : QString();
}

CableTable::CableTable(const QStringList& headers)
    : DataTable(headers, true, ui::row14, true)
{
    setMouseTracking(true);
    connect(this, &QTableWidget::cellClicked, this, [this](int row) { toggle(row); });
}

data::Rows CableTable::view()
{
    m_groups.clear();
    data::Rows rows;
    for (const data::ShownCable& shown : data::cableShown(m_rows, m_sort, m_open)) {
        m_groups.push_back(shown.group);
        rows.append(shown.row);
    }
    return rows;
}

QString CableTable::cellText(qsizetype row, qsizetype column) const
{
    const QString text = DataTable::cellText(row, column);
    const auto group = m_groups[row];
    if (!group || column != data::cablePair) {
        return text;
    }
    // Open/close mark on the pair number of a Laranja/Violeta group.
    return (m_open.contains(*group) ? data::cableGroupOpen : data::cableGroupClosed) + u' ' + text;
}

QString CableTable::rowTip(qsizetype row) const
{
    const auto group = m_groups[row];
    return group ? data::cableGroupTips[m_open.contains(*group) ? 1 : 0] : QString();
}

int CableTable::markRoom(qsizetype column) const
{
    // From the data: the open/close mark of the group rows on their pair number.
    const bool groups = std::ranges::any_of(m_groups, [](const auto& g) { return g.has_value(); });
    return column == data::cablePair && groups ? 16 : 0;
}

void CableTable::toggle(int row)
{
    if (row < 0 || std::size_t(row) >= m_groups.size() || !m_groups[row]) {
        return;
    }
    const qsizetype group = *m_groups[row];
    if (!m_open.erase(group)) {
        m_open.insert(group);
    }
    // Rows below move: a selected row index would now point elsewhere.
    clearSelection();
    refill();
}

void CableTable::mouseMoveEvent(QMouseEvent* event)
{
    const QModelIndex index = indexAt(event->position().toPoint());
    if (index.isValid() && m_groups[index.row()]) {
        viewport()->setCursor(Qt::PointingHandCursor);
    } else {
        viewport()->unsetCursor();
    }
    DataTable::mouseMoveEvent(event);
}

void CableTable::keyPressEvent(QKeyEvent* event)
{
    const int key = event->key();
    if ((key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) && currentRow() >= 0) {
        toggle(currentRow());
        return;
    }
    DataTable::keyPressEvent(event);
}

void CellDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    fillSelected(painter, option);
    QStyledItemDelegate::paint(painter, option, index);
}

void CellDelegate::initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const
{
    QStyledItemDelegate::initStyleOption(option, index);
    if (option->state & QStyle::State_Selected) {
        option->palette.setColor(QPalette::Text, ui::color(theme::palette().selectedText));
        option->state &= ~(QStyle::State_Selected | QStyle::State_HasFocus);
    }
}

FoundDelegate::FoundDelegate(DataTable* table)
    : CellDelegate(table)
{
}

void FoundDelegate::initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const
{
    const bool selected = option->state & QStyle::State_Selected;
    CellDelegate::initStyleOption(option, index);
    const auto* table = static_cast<const DataTable*>(parent());
    if (!selected && table->found().contains({index.row(), index.column()})) {
        option->palette.setColor(QPalette::Text, ui::color(theme::palette().found));
    }
}

void SwatchDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const QString name = index.data().toString().trimmed();
    const auto swatchColor = data::colorSwatch(name);
    if (!swatchColor) {
        CellDelegate::paint(painter, option, index);
        return;
    }
    const Background b = drawBackground(painter, option, [&](QStyleOptionViewItem* o) { initStyleOption(o, index); });
    const QRectF cell = option.rect;
    const double left = cell.left() + (cell.width() - block) / 2;
    const QRectF square(left, cell.center().y() - swatch / 2.0, swatch, swatch);
    painter->save();
    painter->setClipRect(cell);
    painter->setRenderHint(QPainter::Antialiasing);
    // Square border in the theme's line color, as the Rust app.
    painter->setPen(ui::color(theme::palette().line));
    painter->setBrush(ui::color(*swatchColor));
    painter->drawRoundedRect(square, 2, 2);
    painter->setPen(b.color);
    painter->setFont(b.option.font);
    const QRectF text(square.right() + gap, cell.top(), cell.right() - square.right(), cell.height());
    painter->drawText(text, Qt::AlignVCenter | Qt::AlignLeft, name);
    painter->restore();
}

void EquationDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const Background b = drawBackground(painter, option, [&](QStyleOptionViewItem* o) { initStyleOption(o, index); });
    const QRectF rect = QRectF(option.rect).adjusted(ui::cellPadding, 0, -ui::cellPadding, 0);
    const QString equals = QStringLiteral(" = ");
    const qsizetype at = b.text.indexOf(equals);
    if (at < 0) {
        ui::drawHtml(painter, rect, ui::mathHtml(b.text), b.option.font, b.color);
        return;
    }
    // Every "=" of the column at one place: the left sides right aligned in the width of the widest.
    const QFontMetricsF metrics(b.option.font);
    double leftW = 0;
    for (int r = 0; r < index.model()->rowCount(); ++r) {
        const QString rule = index.model()->index(r, index.column()).data().toString();
        if (const qsizetype split = rule.indexOf(equals); split >= 0) {
            leftW = std::max(leftW, metrics.horizontalAdvance(rule.left(split)));
        }
    }
    painter->save();
    painter->setFont(b.option.font);
    painter->setPen(b.color);
    painter->drawText(QRectF(rect.left(), rect.top(), leftW, rect.height()), Qt::AlignVCenter | Qt::AlignRight,
                      b.text.left(at));
    double x = rect.left() + leftW + 4;
    painter->drawText(QRectF(x, rect.top(), rect.right() - x, rect.height()), Qt::AlignVCenter | Qt::AlignLeft,
                      QStringLiteral("="));
    painter->restore();
    x += metrics.horizontalAdvance(u'=') + 4;
    ui::drawHtml(painter, QRectF(x, rect.top(), rect.right() - x, rect.height()), ui::mathHtml(b.text.mid(at + 3)),
                 b.option.font, b.color);
}

void MathHeader::paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const
{
    const QString text = model() ? model()->headerData(logicalIndex, Qt::Horizontal).toString() : QString();
    if (!text.contains(u"S_F")) {
        QHeaderView::paintSection(painter, rect, logicalIndex);
        return;
    }
    QStyleOptionHeader option;
    initStyleOption(&option);
    option.rect = rect;
    option.section = logicalIndex;
    style()->drawControl(QStyle::CE_Header, &option, painter, this);
    QFont bold = font();
    bold.setBold(true);
    ui::drawHtml(painter, rect, ui::mathHtml(text), bold, palette().color(QPalette::ButtonText), true);
}

SearchRow::SearchRow(DataTable* table)
    : input(new QLineEdit)
    , active(new QLabel(QStringLiteral("Filtro ativo")))
    , go(new QPushButton(QStringLiteral("Ir")))
    , m_table(table)
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    input->setPlaceholderText(QStringLiteral("Buscar na tabela"));
    input->setObjectName(QStringLiteral("searchInput"));
    // A screen reader says what the screen shows.
    input->setAccessibleName(input->placeholderText());
    input->setClearButtonEnabled(true);
    ui::installField(input);
    connect(input, &QLineEdit::textChanged, this, [this](const QString& text) {
        active->setVisible(!text.trimmed().isEmpty());
        m_table->filter(text);
    });
    connect(input, &QLineEdit::returnPressed, this, &SearchRow::select);
    active->setObjectName(QStringLiteral("filterActive"));
    // Kept in the layout while hidden: the label coming or going never moves the field.
    QSizePolicy policy = active->sizePolicy();
    policy.setRetainSizeWhenHidden(true);
    active->setSizePolicy(policy);
    active->setVisible(false);
    go->setFixedWidth(42);
    connect(go, &QPushButton::clicked, this, &SearchRow::select);
    layout->addWidget(input, 1);
    layout->addWidget(active);
    layout->addWidget(go);
}

void SearchRow::select()
{
    m_table->clearSelection();
    m_table->mark(input->text());
}

namespace {

/// (row, column) of the selected cells; with none, the cells "Ir" marked, as in the Rust app.
data::Cells selectedCells(const DataTable* table)
{
    data::Cells cells;
    for (const QModelIndex& index : table->selectionModel()->selectedIndexes()) {
        cells.emplace(index.row(), index.column());
    }
    return cells.empty() ? table->found() : cells;
}

data::Rows shownRows(const DataTable* table, const std::set<qsizetype>& rows)
{
    data::Rows out;
    for (const qsizetype r : rows) {
        out.append(table->shown()[r].mid(0, table->columnCount()));
    }
    return out;
}

} // namespace

QString valueText(const DataTable* table)
{
    return data::cellsTsv(table->shown(), selectedCells(table));
}

QString rowsText(const DataTable* table)
{
    std::set<qsizetype> rows;
    for (const auto& [row, column] : selectedCells(table)) {
        rows.insert(row);
    }
    return data::tsv(shownRows(table, rows));
}

QString tableText(const DataTable* table)
{
    std::set<qsizetype> rows;
    for (qsizetype r = 0; r < table->shown().size(); ++r) {
        rows.insert(r);
    }
    return data::tsv(data::Rows{table->headers()} + shownRows(table, rows));
}

void copySelection(const DataTable* table)
{
    const auto cells = selectedCells(table).size();
    const bool all = !table->shown().isEmpty() && cells == std::size_t(table->shown().size() * table->columnCount());
    ui::copyText(all ? tableText(table) : valueText(table));
}

void installCopy(DataTable* table, MenuExtra extra)
{
    table->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(table, &QWidget::customContextMenuRequested, table, [table, extra](const QPoint& pos) {
        // Right click on a cell, as in the Rust app: the cell is selected and the menu copies it, its row or the table.
        QTableWidgetItem* item = table->itemAt(pos);
        if (item) {
            table->setCurrentItem(item);
        }
        QMenu menu(table);
        menu.addAction(data::copyValue, table, [table] { ui::copyText(valueText(table)); });
        menu.addAction(data::copyRow, table, [table] { ui::copyText(rowsText(table)); });
        menu.addAction(data::copyTable, table, [table] { ui::copyText(tableText(table)); });
        if (extra) {
            extra(&menu, item ? item->row() : -1);
        }
        menu.exec(table->viewport()->mapToGlobal(pos));
    });
    QHeaderView* header = table->horizontalHeader();
    header->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(header, &QWidget::customContextMenuRequested, table, [table, header](const QPoint& pos) {
        // Right click on the header, as in the Rust app: copy the header or the table.
        QMenu menu(table);
        menu.addAction(data::copyHeader, table, [table] { ui::copyText(data::tsv({table->headers()})); });
        menu.addAction(data::copyTable, table, [table] { ui::copyText(tableText(table)); });
        menu.exec(header->mapToGlobal(pos));
    });
    // The cell clicked, also on a cable group row, which a click opens or closes (and so clears the selection).
    QObject::connect(table, &QTableWidget::itemDoubleClicked, table, [table](QTableWidgetItem* item) {
        ui::copyText(data::tsv({{table->shown()[item->row()].value(item->column())}}));
    });
}

} // namespace table
