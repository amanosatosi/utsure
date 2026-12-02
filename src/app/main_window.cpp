#include "main_window.hpp"
#include "startup_profile.hpp"

#include "batch_import_planner.hpp"
#include "encode_job_duplicate.hpp"
#include "encode_job_runner_controller.hpp"
#include "forced_queue_notification.hpp"
#include "preview_audio_controller.hpp"
#include "preview_frame_renderer_controller.hpp"
#include "preview_surface_widget.hpp"
#include "trim_timeline_widget.hpp"
#include "ui_font.hpp"
#include "windows_taskbar_progress.hpp"
#include "utsure/core/build_info.hpp"
#include "utsure/core/job/batch_parallelism.hpp"
#include "utsure/core/job/encode_job_preflight.hpp"
#include "utsure/core/media/audio_stream_selection.hpp"
#include "utsure/core/media/media_inspector.hpp"
#include "utsure/core/media/source_import_paths.hpp"
#include "utsure/core/subtitles/subtitle_auto_selection.hpp"
#include "utsure/core/subtitles/thumbnail_preroll.hpp"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCloseEvent>
#include <QCursor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDebug>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QFutureWatcher>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHash>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QLoggingCategory>
#include <QMessageBox>
#include <QMetaObject>
#include <QMimeData>
#include <QMenu>
#include <QModelIndex>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPromise>
#include <QPushButton>
#include <QResizeEvent>
#include <QRunnable>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QSizePolicy>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTime>
#include <QTimer>
#include <QToolButton>
#include <QThreadPool>
#include <QUrl>
#include <QVariant>
#include <QVBoxLayout>
#include <QWidget>
#include <QTextCursor>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <string_view>
#include <system_error>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX 1
#endif
#include <windows.h>
#include <dwmapi.h>
#include <psapi.h>

#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif

#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif

#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif
#endif

namespace {

struct PathFieldWidgets final {
    QWidget *container{nullptr};
    QLineEdit *line_edit{nullptr};
    QPushButton *browse_button{nullptr};
};

Q_LOGGING_CATEGORY(previewPlaybackLog, "utsure.preview.playback")

constexpr int kProfileCustomData = -1;
constexpr int kProfileSaveCurrentData = -2;

struct ProcessMemorySnapshot final {
    std::uint64_t rss_bytes{0};
    std::uint64_t peak_rss_bytes{0};
};

std::optional<ProcessMemorySnapshot> sample_process_memory() noexcept {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) == 0) {
        return std::nullopt;
    }
    return ProcessMemorySnapshot{
        .rss_bytes = static_cast<std::uint64_t>(counters.WorkingSetSize),
        .peak_rss_bytes = static_cast<std::uint64_t>(counters.PeakWorkingSetSize)
    };
#else
    return std::nullopt;
#endif
}

QString to_qstring(std::string_view text) {
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

QString bool_text(const bool value) {
    return value ? "true" : "false";
}

QString video_file_filter() {
    return "Video Files (*.avi *.mkv *.mov *.mp4 *.webm);;All Files (*)";
}

QString output_file_filter() {
    return "Video Files (*.mkv *.mp4 *.mov *.m4v *.webm);;All Files (*)";
}

QString subtitle_file_filter() {
    return "Subtitle Files (*.ass *.ssa);;All Files (*)";
}

QString subtitle_format_hint_for_path(const QString &subtitle_path) {
    QString format_hint = QFileInfo(subtitle_path).suffix().trimmed().toLower();
    if (format_hint.isEmpty()) {
        format_hint = "ass";
    }
    return format_hint;
}

QString image_file_filter() {
    return "Image Files (*.png *.jpg *.jpeg *.webp *.bmp *.tif *.tiff);;All Files (*)";
}

QString format_preflight_issue(const utsure::core::job::EncodeJobPreflightIssue &issue) {
    QString line = QString("[%1] %2")
        .arg(to_qstring(utsure::core::job::to_string(issue.severity)))
        .arg(to_qstring(issue.message));

    if (!issue.actionable_hint.empty()) {
        line += QString("\nHint: %1").arg(to_qstring(issue.actionable_hint));
    }

    return line;
}

QString format_time_us(const qint64 microseconds, const bool include_milliseconds = true) {
    const auto total_milliseconds = std::max<qint64>(0, microseconds / 1000);
    const auto milliseconds = total_milliseconds % 1000;
    const auto total_seconds = total_milliseconds / 1000;
    const auto seconds = total_seconds % 60;
    const auto minutes = (total_seconds / 60) % 60;
    const auto hours = total_seconds / 3600;

    if (include_milliseconds) {
        return QString("%1:%2:%3.%4")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'))
            .arg(milliseconds, 3, 10, QChar('0'));
    }

    return QString("%1:%2:%3")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

QString format_duration_ms(const qint64 milliseconds) {
    if (milliseconds < 0) {
        return "--";
    }

    return format_time_us(milliseconds * 1000, false);
}

QString format_file_size(const qint64 bytes) {
    if (bytes < 0) {
        return "--";
    }

    constexpr qint64 kKilobyte = 1024;
    constexpr qint64 kMegabyte = 1024 * 1024;
    constexpr qint64 kGigabyte = 1024 * 1024 * 1024;

    if (bytes >= kGigabyte) {
        return QString("%1 GB")
            .arg(QString::number(static_cast<double>(bytes) / static_cast<double>(kGigabyte), 'f', 2));
    }

    if (bytes >= kMegabyte) {
        return QString("%1 MB")
            .arg(QString::number(static_cast<double>(bytes) / static_cast<double>(kMegabyte), 'f', 2));
    }

    if (bytes >= kKilobyte) {
        return QString("%1 KB")
            .arg(QString::number(static_cast<double>(bytes) / static_cast<double>(kKilobyte), 'f', 1));
    }

    return QString("%1 B").arg(bytes);
}

double rational_to_double(const utsure::core::media::Rational &value) {
    if (!value.is_valid()) {
        return 0.0;
    }

    return static_cast<double>(value.numerator) / static_cast<double>(value.denominator);
}

struct PreviewJumpTiming final {
    double frame_rate{0.0};
    QString frame_rate_summary{};
};

PreviewJumpTiming preview_jump_timing_for_job(const MainWindow::UiEncodeJob &job) {
    if (job.inspected_source_info.has_value() && job.inspected_source_info->primary_video_stream.has_value()) {
        const auto &frame_rate = job.inspected_source_info->primary_video_stream->average_frame_rate;
        const double frame_rate_value = rational_to_double(frame_rate);
        if (frame_rate_value > 0.0) {
            return PreviewJumpTiming{
                .frame_rate = frame_rate_value,
                .frame_rate_summary = QString("%1/%2 (%3 fps)")
                                          .arg(frame_rate.numerator)
                                          .arg(frame_rate.denominator)
                                          .arg(QString::number(frame_rate_value, 'f', 3))
            };
        }
    }

    constexpr qint64 kFallbackFrameStepUs = 41708;
    const double fallback_frame_rate = 1000000.0 / static_cast<double>(kFallbackFrameStepUs);
    return PreviewJumpTiming{
        .frame_rate = fallback_frame_rate,
        .frame_rate_summary = QString("Approx. %1 fps").arg(QString::number(fallback_frame_rate, 'f', 3))
    };
}

qint64 preview_frame_index_for_time_us(const qint64 time_us, const PreviewJumpTiming &timing) {
    if (timing.frame_rate <= 0.0) {
        return 0;
    }

    const long double frame_index =
        (static_cast<long double>(std::max<qint64>(time_us, 0)) * static_cast<long double>(timing.frame_rate)) /
        1000000.0L;
    return std::max<qint64>(0, static_cast<qint64>(std::llround(frame_index)));
}

qint64 preview_time_us_for_frame_index(const qint64 frame_index, const PreviewJumpTiming &timing) {
    if (timing.frame_rate <= 0.0) {
        return 0;
    }

    const long double time_us =
        (static_cast<long double>(std::max<qint64>(frame_index, 0)) * 1000000.0L) /
        static_cast<long double>(timing.frame_rate);
    return std::max<qint64>(0, static_cast<qint64>(std::llround(time_us)));
}

std::optional<qint64> parse_nonnegative_integer_text(const QString &text) {
    bool ok = false;
    const qlonglong value = text.trimmed().toLongLong(&ok, 10);
    if (!ok || value < 0) {
        return std::nullopt;
    }

    return static_cast<qint64>(value);
}

std::optional<qint64> parse_preview_jump_time_text(const QString &text, const PreviewJumpTiming &timing) {
    const QString normalized = text.trimmed();
    if (normalized.isEmpty()) {
        return std::nullopt;
    }

    const QStringList parts = normalized.split(':');
    if (parts.isEmpty() || parts.size() > 4) {
        return std::nullopt;
    }

    if (parts.size() == 4) {
        bool hours_ok = false;
        bool minutes_ok = false;
        bool seconds_ok = false;
        bool frames_ok = false;
        const qlonglong hours = parts[0].trimmed().toLongLong(&hours_ok, 10);
        const qlonglong minutes = parts[1].trimmed().toLongLong(&minutes_ok, 10);
        const qlonglong seconds = parts[2].trimmed().toLongLong(&seconds_ok, 10);
        const qlonglong frame_in_second = parts[3].trimmed().toLongLong(&frames_ok, 10);
        if (!hours_ok || !minutes_ok || !seconds_ok || !frames_ok ||
            hours < 0 || minutes < 0 || seconds < 0 || frame_in_second < 0 || timing.frame_rate <= 0.0) {
            return std::nullopt;
        }

        const qint64 nominal_frames_per_second =
            std::max<qint64>(1, static_cast<qint64>(std::ceil(timing.frame_rate)));
        if (frame_in_second >= nominal_frames_per_second) {
            return std::nullopt;
        }

        const long double whole_seconds = static_cast<long double>(hours * 3600 + minutes * 60 + seconds);
        const long double frame_offset_us =
            (static_cast<long double>(frame_in_second) * 1000000.0L) /
            static_cast<long double>(timing.frame_rate);
        return std::max<qint64>(
            0,
            static_cast<qint64>(std::llround((whole_seconds * 1000000.0L) + frame_offset_us))
        );
    }

    qlonglong hours = 0;
    qlonglong minutes = 0;
    long double seconds = 0.0L;

    if (parts.size() == 3) {
        bool hours_ok = false;
        bool minutes_ok = false;
        bool seconds_ok = false;
        hours = parts[0].trimmed().toLongLong(&hours_ok, 10);
        minutes = parts[1].trimmed().toLongLong(&minutes_ok, 10);
        seconds = parts[2].trimmed().toDouble(&seconds_ok);
        if (!hours_ok || !minutes_ok || !seconds_ok) {
            return std::nullopt;
        }
    } else if (parts.size() == 2) {
        bool minutes_ok = false;
        bool seconds_ok = false;
        minutes = parts[0].trimmed().toLongLong(&minutes_ok, 10);
        seconds = parts[1].trimmed().toDouble(&seconds_ok);
        if (!minutes_ok || !seconds_ok) {
            return std::nullopt;
        }
    } else {
        bool seconds_ok = false;
        seconds = parts[0].trimmed().toDouble(&seconds_ok);
        if (!seconds_ok) {
            return std::nullopt;
        }
    }

    if (hours < 0 || minutes < 0 || seconds < 0.0L) {
        return std::nullopt;
    }

    const long double total_seconds =
        (static_cast<long double>(hours) * 3600.0L) +
        (static_cast<long double>(minutes) * 60.0L) +
        seconds;
    return std::max<qint64>(0, static_cast<qint64>(std::llround(total_seconds * 1000000.0L)));
}

bool text_matches_english_audio_metadata(const QString &text) {
    const QString normalized = text.trimmed().toLower();
    return normalized == "eng" || normalized == "en" || normalized == "english";
}

QString audio_language_display(const utsure::core::media::AudioStreamInfo &audio_stream) {
    if (utsure::core::media::audio_stream_has_explicit_japanese_metadata(audio_stream)) {
        return "Japanese";
    }

    if (audio_stream.language_tag.has_value() && text_matches_english_audio_metadata(to_qstring(*audio_stream.language_tag))) {
        return "English";
    }
    if (audio_stream.title.has_value() && text_matches_english_audio_metadata(to_qstring(*audio_stream.title))) {
        return "English";
    }
    if (audio_stream.language_tag.has_value() && !audio_stream.language_tag->empty()) {
        return to_qstring(*audio_stream.language_tag).toUpper();
    }
    return "Unknown";
}

QString audio_channel_display(const utsure::core::media::AudioStreamInfo &audio_stream) {
    switch (audio_stream.channel_count) {
    case 1:
        return "1.0";
    case 2:
        return "2.0";
    case 6:
        return "5.1";
    case 8:
        return "7.1";
    default:
        return QString("%1 ch").arg(audio_stream.channel_count);
    }
}

QString format_audio_track_display(const utsure::core::media::AudioStreamInfo &audio_stream, const int ordinal) {
    QString summary = QString("%1 - %2 %3 - %4 kHz")
        .arg(audio_language_display(audio_stream))
        .arg(to_qstring(audio_stream.codec_name).toUpper())
        .arg(audio_channel_display(audio_stream))
        .arg(audio_stream.sample_rate > 0 ? audio_stream.sample_rate / 1000 : 0);

    if (audio_stream.title.has_value()) {
        const QString title = to_qstring(*audio_stream.title).trimmed();
        if (!title.isEmpty() && title.compare(audio_language_display(audio_stream), Qt::CaseInsensitive) != 0) {
            summary += QString(" - %1").arg(title);
        }
    }
    if (audio_stream.disposition_default) {
        summary += " - Default";
    }
    if (ordinal > 0) {
        summary = QString("Track %1: %2").arg(ordinal).arg(summary);
    }
    return summary;
}

QString format_audio_track_display(const utsure::core::media::MediaSourceInfo &source_info) {
    if (!source_info.primary_audio_stream.has_value()) {
        return "No source audio detected";
    }

    const auto stream_index = source_info.primary_audio_stream->stream_index;
    const auto iterator = std::find_if(
        source_info.audio_streams.begin(),
        source_info.audio_streams.end(),
        [stream_index](const auto &stream) {
            return stream.stream_index == stream_index;
        }
    );
    const int ordinal = iterator == source_info.audio_streams.end()
        ? 0
        : static_cast<int>(std::distance(source_info.audio_streams.begin(), iterator)) + 1;
    return format_audio_track_display(*source_info.primary_audio_stream, ordinal);
}

QString basename_from_path(const QString &path_text) {
    return QFileInfo(path_text).fileName();
}

QString display_text_or_fallback(const QString &text, const QString &fallback_text) {
    const QString normalized_text = text.trimmed();
    return normalized_text.isEmpty() ? fallback_text : normalized_text;
}

QString output_naming_token_label(const utsure::core::job::OutputNamingTokenType type) {
    switch (type) {
    case utsure::core::job::OutputNamingTokenType::selected_text:
        return "Selected text";
    case utsure::core::job::OutputNamingTokenType::source_folder_name:
        return "Source folder name";
    case utsure::core::job::OutputNamingTokenType::sequence_number:
        return "Sequence number";
    case utsure::core::job::OutputNamingTokenType::codec:
        return "Codec";
    case utsure::core::job::OutputNamingTokenType::resolution:
        return "Resolution";
    default:
        return "Unknown";
    }
}

QString output_naming_token_type_text(const utsure::core::job::OutputNamingTokenType type) {
    return QString::fromUtf8(utsure::core::job::OutputNaming::to_string(type));
}

QString queue_source_display_name(const MainWindow::UiEncodeJob &job) {
    const QString explicit_name = job.source_name.trimmed();
    if (!explicit_name.isEmpty()) {
        return explicit_name;
    }

    const QString inferred_name = QFileInfo(job.source_path.trimmed()).fileName().trimmed();
    return inferred_name.isEmpty() ? "(no file)" : inferred_name;
}

QString queue_type_display_name(const MainWindow::UiEncodeJob &job) {
    const QString explicit_type = job.type_label.trimmed();
    if (!explicit_type.isEmpty()) {
        return explicit_type;
    }

    const QString source_suffix = QFileInfo(job.source_path.trimmed()).suffix().trimmed().toLower();
    return source_suffix.isEmpty() ? "-" : "." + source_suffix;
}

QString queue_output_display_name(const MainWindow::UiEncodeJob &job) {
    return display_text_or_fallback(basename_from_path(job.output_path), "(unset)");
}

QColor status_color_for_state(const MainWindow::UiJobState state) {
    switch (state) {
    case MainWindow::UiJobState::completed:
        return QColor("#4ecb71");
    case MainWindow::UiJobState::failed:
    case MainWindow::UiJobState::canceled:
        return QColor("#f74f4f");
    case MainWindow::UiJobState::starting:
    case MainWindow::UiJobState::running:
    case MainWindow::UiJobState::cancel_requested:
    case MainWindow::UiJobState::finishing:
        return QColor("#b241ff");
    case MainWindow::UiJobState::queued:
    default:
        return QColor("#8b8b99");
    }
}

QBrush foreground_for_state(const MainWindow::UiJobState state) {
    return QBrush(status_color_for_state(state));
}

// Keep the completion state independent from the selection stylesheet. Use
// a dedicated role rather than inspecting the translated status text.
constexpr int kQueueJobStateRole = Qt::UserRole + 1;
constexpr int kQueueStatusColumn = 2;

class QueueSelectionDelegate final : public QStyledItemDelegate {
public:
    explicit QueueSelectionDelegate(QTableWidget *table)
        : QStyledItemDelegate(table), table_(table) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override {
        const bool completed =
            index.siblingAtColumn(kQueueStatusColumn).data(kQueueJobStateRole).toInt() ==
            static_cast<int>(MainWindow::UiJobState::completed);
        if (!completed || !(option.state & QStyle::State_Selected)) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }

        QStyleOptionViewItem item(option);
        initStyleOption(&item, index);
        painter->save();
        painter->setClipRect(item.rect, Qt::IntersectClip);

        // All cells use the same row-wide coordinates, including when the
        // user resizes columns or scrolls horizontally. No per-cell gradients.
        const auto *header = table_->horizontalHeader();
        const qreal left = -header->offset();
        const qreal width = std::max(1, header->length());
        QLinearGradient gradient(left, 0, left + width, 0);
        gradient.setColorAt(0.0, QColor("#2c163d"));
        gradient.setColorAt(0.23, QColor("#2c163d"));
        gradient.setColorAt(0.55, QColor("#204b32"));
        gradient.setColorAt(1.0, QColor("#2c163d"));
        painter->fillRect(item.rect, gradient);

        // The queue stylesheet normally paints an opaque purple selection on
        // top of item backgrounds. Draw only the standard checkbox and text
        // here so it cannot cover the completed-row gradient.
        const auto *style = table_->style();
        if (item.features.testFlag(QStyleOptionViewItem::HasCheckIndicator)) {
            QStyleOptionViewItem check(item);
            check.rect = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &item, table_);
            check.state &= ~(QStyle::State_On | QStyle::State_Off | QStyle::State_NoChange |
                             QStyle::State_HasFocus);
            switch (item.checkState) {
            case Qt::Checked: check.state |= QStyle::State_On; break;
            case Qt::PartiallyChecked: check.state |= QStyle::State_NoChange; break;
            case Qt::Unchecked: check.state |= QStyle::State_Off; break;
            }
            style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &check, painter, table_);
        }

        if (item.features.testFlag(QStyleOptionViewItem::HasDisplay)) {
            const QRect text_rect =
                style->subElementRect(QStyle::SE_ItemViewItemText, &item, table_).adjusted(3, 0, -3, 0);
            painter->setFont(item.font);
            painter->setPen(index.column() == kQueueStatusColumn
                ? QColor("#91dfa6") : QColor("#f4f4f8"));
            const QString text = QFontMetrics(item.font).elidedText(
                item.text, item.textElideMode, std::max(0, text_rect.width()));
            painter->drawText(text_rect, QStyle::visualAlignment(item.direction, item.displayAlignment), text);
        }
        painter->restore();
    }

private:
    QTableWidget *table_;
};

QIcon fixed_color_icon_from_pixmap(const QPixmap &pixmap) {
    QIcon icon;
    icon.addPixmap(pixmap, QIcon::Normal, QIcon::Off);
    icon.addPixmap(pixmap, QIcon::Normal, QIcon::On);
    icon.addPixmap(pixmap, QIcon::Disabled, QIcon::Off);
    icon.addPixmap(pixmap, QIcon::Disabled, QIcon::On);
    icon.addPixmap(pixmap, QIcon::Active, QIcon::Off);
    icon.addPixmap(pixmap, QIcon::Active, QIcon::On);
    icon.addPixmap(pixmap, QIcon::Selected, QIcon::Off);
    icon.addPixmap(pixmap, QIcon::Selected, QIcon::On);
    return icon;
}

QIcon load_resource_icon(const QString &resource_path, const QSize &icon_size, QString *failure_reason = nullptr) {
    if (resource_path.isEmpty()) {
        if (failure_reason != nullptr) {
            *failure_reason = "Empty resource path.";
        }
        return {};
    }

    const qreal device_pixel_ratio = qApp->devicePixelRatio();
    const QString cache_key = QString("utsure-icon:%1:%2x%3@%4")
        .arg(resource_path).arg(icon_size.width()).arg(icon_size.height()).arg(device_pixel_ratio);
    QPixmap pixmap;
    if (QPixmapCache::find(cache_key, &pixmap)) {
        return fixed_color_icon_from_pixmap(pixmap);
    }
    pixmap = QIcon(resource_path).pixmap(icon_size, device_pixel_ratio);
    if (pixmap.isNull()) {
        if (failure_reason != nullptr) {
            *failure_reason = QString("Could not load image resource: %1").arg(resource_path);
        }
        return {};
    }
    QPixmapCache::insert(cache_key, pixmap);
    return fixed_color_icon_from_pixmap(pixmap);
}

class SourceDropOverlayWidget final : public QWidget {
public:
    explicit SourceDropOverlayWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setObjectName("SourceDropOverlay");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);

        auto *root_layout = new QVBoxLayout(this);
        root_layout->setContentsMargins(32, 32, 32, 32);
        root_layout->addStretch(1);

        auto *card = new QFrame(this);
        card->setObjectName("SourceDropOverlayCard");
        card->setMinimumWidth(560);
        card->setMaximumWidth(700);
        card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

        auto *card_layout = new QHBoxLayout(card);
        card_layout->setContentsMargins(26, 24, 26, 24);
        card_layout->setSpacing(22);

        auto *illustration = new QFrame(card);
        illustration->setObjectName("SourceDropOverlayIllustration");
        illustration->setFixedSize(136, 136);
        auto *illustration_layout = new QVBoxLayout(illustration);
        illustration_layout->setContentsMargins(0, 0, 0, 0);

        auto *icon_label = new QLabel(illustration);
        icon_label->setObjectName("SourceDropOverlayIcon");
        icon_label->setAlignment(Qt::AlignCenter);
        const QIcon icon = load_resource_icon(":/icons/add.png", QSize(58, 58));
        if (!icon.isNull()) {
            icon_label->setPixmap(icon.pixmap(58, 58));
        } else {
            icon_label->setText("+");
        }
        illustration_layout->addWidget(icon_label, 1);

        auto *copy_column = new QWidget(card);
        copy_column->setProperty("chromeTransparent", true);
        copy_column->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        auto *copy_layout = new QVBoxLayout(copy_column);
        copy_layout->setContentsMargins(0, 0, 0, 0);
        copy_layout->setSpacing(8);

        auto *eyebrow_label = new QLabel("SOURCE IMPORT", copy_column);
        eyebrow_label->setObjectName("SourceDropOverlayEyebrow");
        eyebrow_label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *title_label = new QLabel("Drop videos anywhere to add them to the queue", copy_column);
        title_label->setObjectName("SourceDropOverlayTitle");
        title_label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        title_label->setMinimumWidth(360);
        title_label->setWordWrap(true);

        auto *body_label = new QLabel(
            "Local files and folders are accepted. Folders are scanned one level deep and only supported video files "
            "are added.",
            copy_column
        );
        body_label->setObjectName("SourceDropOverlayBody");
        body_label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        body_label->setWordWrap(true);

        copy_layout->addWidget(eyebrow_label);
        copy_layout->addWidget(title_label);
        copy_layout->addWidget(body_label);
        copy_layout->addStretch(1);

        card_layout->addWidget(illustration, 0, Qt::AlignVCenter);
        card_layout->addWidget(copy_column, 1);

        root_layout->addWidget(card, 0, Qt::AlignCenter);
        root_layout->addStretch(1);
        hide();
    }
};

void refresh_widget_style(QWidget *widget) {
    if (widget == nullptr || widget->style() == nullptr) {
        return;
    }

    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

void apply_icon_or_text(
    QAbstractButton *button,
    const QString &resource_path,
    const QString &fallback_text,
    const QSize &icon_size,
    const int compact_width,
    const int fixed_height,
    const bool expand_for_text_fallback
) {
    if (button == nullptr) {
        return;
    }

    QString failure_reason{};
    const QIcon icon = load_resource_icon(resource_path, icon_size, &failure_reason);
    const bool has_icon = !icon.isNull();
    const bool fallback_changed = button->property("iconFallback").toBool() != !has_icon;

    button->setIconSize(icon_size);
    button->setIcon(has_icon ? icon : QIcon{});
    button->setText(has_icon ? QString{} : fallback_text);
    button->setProperty("iconFallback", !has_icon);
    button->setFixedHeight(fixed_height);

    if (has_icon || !expand_for_text_fallback) {
        button->setMinimumWidth(compact_width);
        button->setMaximumWidth(compact_width);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    } else {
        button->setMinimumWidth(std::max(compact_width, button->fontMetrics().horizontalAdvance(fallback_text) + 18));
        button->setMaximumWidth(QWIDGETSIZE_MAX);
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    }

    if (auto *tool_button = qobject_cast<QToolButton *>(button)) {
        tool_button->setToolButtonStyle(has_icon ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextOnly);
    }

    if (!has_icon) {
        qWarning().noquote()
            << QString("Icon fallback active for '%1': %2").arg(resource_path, failure_reason);
    }

    if (fallback_changed && button->testAttribute(Qt::WA_WState_Polished)) {
        refresh_widget_style(button);
    }
}

void apply_native_caption_accent(QWidget *window) {
    if (window == nullptr) {
        return;
    }

#ifdef _WIN32
    const auto hwnd = reinterpret_cast<HWND>(window->winId());
    if (hwnd == nullptr) {
        return;
    }

    const COLORREF caption_color = RGB(255, 206, 46);
    const COLORREF text_color = RGB(17, 17, 17);
    const COLORREF border_color = RGB(204, 165, 36);

    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &caption_color, sizeof(caption_color));
    DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &text_color, sizeof(text_color));
    DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &border_color, sizeof(border_color));
#else
    Q_UNUSED(window);
#endif
}

PathFieldWidgets create_path_field(QWidget *parent, const QString &placeholder_text, const QString &browse_tooltip) {
    auto *container = new QWidget(parent);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *line_edit = new QLineEdit(container);
    line_edit->setPlaceholderText(placeholder_text);

    auto *browse_button = new QPushButton(container);
    browse_button->setProperty("browseButton", true);
    browse_button->setToolTip(browse_tooltip);
    browse_button->setCursor(Qt::PointingHandCursor);
    apply_icon_or_text(browse_button, ":/icons/browse.png", "...", QSize(15, 15), 30, 30, false);

    layout->addWidget(line_edit, 1);
    layout->addWidget(browse_button);

    return PathFieldWidgets{
        .container = container,
        .line_edit = line_edit,
        .browse_button = browse_button
    };
}

QToolButton *create_toolbar_button(
    const QString &icon_path,
    const QString &fallback_text,
    const QString &tooltip,
    QWidget *parent
) {
    auto *button = new QToolButton(parent);
    button->setProperty("toolbarButton", true);
    button->setToolTip(tooltip);
    button->setCursor(Qt::PointingHandCursor);
    apply_icon_or_text(button, icon_path, fallback_text, QSize(16, 16), 30, 30, true);
    return button;
}

QWidget *wrap_in_scroll_area(QWidget *content, QWidget *parent) {
    auto *scroll_area = new QScrollArea(parent);
    scroll_area->setWidgetResizable(true);
    scroll_area->setFrameShape(QFrame::NoFrame);
    scroll_area->setWidget(content);
    return scroll_area;
}

double clamp_progress_fraction(const double value) {
    return std::clamp(value, 0.0, 1.0);
}

QString format_progress_percentage(const double fraction) {
    return QString("%1%").arg(QString::number(clamp_progress_fraction(fraction) * 100.0, 'f', 1));
}

std::optional<double> encode_progress_fraction_for(
    const utsure::core::job::EncodeJobProgress &progress
) {
    if (progress.stage_fraction.has_value()) {
        return clamp_progress_fraction(*progress.stage_fraction);
    }

    if (progress.stage == utsure::core::job::EncodeJobStage::completed &&
        progress.overall_fraction.has_value()) {
        return clamp_progress_fraction(*progress.overall_fraction);
    }

    return std::nullopt;
}

constexpr int kBusyRingIconSize = 22;

QIcon make_busy_icon(const int phase, const std::optional<double> progress_fraction) {
    // Render at 2x resolution for sharp edges on high-DPI screens. Qt uses
    // logical coordinates with the pixmap's device pixel ratio.
    constexpr qreal kDevicePixelRatio = 2.0;
    QPixmap pixmap(kBusyRingIconSize * 2, kBusyRingIconSize * 2);
    pixmap.setDevicePixelRatio(kDevicePixelRatio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.translate(kBusyRingIconSize / 2.0, kBusyRingIconSize / 2.0);

    QColor track_color("#ffce2e");
    track_color.setAlpha(104);
    const QColor ring_color("#ffce2e");

    // 20px outer diameter in a 22px icon; the toolbar button stays 30px.
    // Both the track and progress use one centerline to avoid overpainting.
    constexpr qreal kRingStrokeWidth = 3.4;
    constexpr qreal kRingOuterRadius = 10.0;
    const qreal centerline_radius = kRingOuterRadius - (kRingStrokeWidth / 2.0);
    const QRectF arc_rect(
        -centerline_radius,
        -centerline_radius,
        centerline_radius * 2.0,
        centerline_radius * 2.0
    );

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(track_color, kRingStrokeWidth, Qt::SolidLine, Qt::FlatCap));
    painter.drawEllipse(arc_rect);

    painter.setPen(QPen(ring_color, kRingStrokeWidth, Qt::SolidLine, Qt::FlatCap));

    // Spin the arc, not its progress: rotation changes only the starting angle,
    // never the sweep. A 6.2% encode remains precisely 22.32 degrees at every
    // animation frame, so the indicator cannot imply more work is completed.
    painter.rotate(static_cast<qreal>(phase) * 30.0);
    if (!progress_fraction.has_value()) {
        // Preparation is indeterminate, so a separate activity arc is valid.
        painter.drawArc(arc_rect, 90 * 16, -70 * 16);
    } else {
        const double progress = clamp_progress_fraction(*progress_fraction);
        if (progress >= 1.0) {
            painter.drawEllipse(arc_rect);
        } else if (progress > 0.0) {
            QPainterPath progress_arc;
            progress_arc.arcMoveTo(arc_rect, 90.0);
            progress_arc.arcTo(arc_rect, 90.0, -progress * 360.0);
            painter.drawPath(progress_arc);
        }
    }

    painter.end();
    // During encoding the Start button is disabled to prevent duplicate jobs.
    // QIcon(pixmap) is automatically tinted gray for a disabled QToolButton.
    // Explicit pixmaps for every mode keep the foreground #ffce2e gold.
    return fixed_color_icon_from_pixmap(pixmap);
}

QString status_prefix_for_session(const QString &job_name, const QString &line) {
    return QString("[%1] %2").arg(job_name, line);
}

bool widget_contains_global_pos(const QWidget *widget, const QPoint &global_pos) {
    if (widget == nullptr || !widget->isVisible()) {
        return false;
    }

    return widget->rect().contains(widget->mapFromGlobal(global_pos));
}

std::pair<qint64, qint64> preview_trim_bounds_for_job(const MainWindow::UiEncodeJob &job) {
    const qint64 bounded_duration_us = std::max<qint64>(job.duration_us, 0);
    const qint64 trim_in_us = std::clamp<qint64>(job.trim_in_us, 0, bounded_duration_us);
    const qint64 trim_out_us = std::clamp<qint64>(
        std::max(job.trim_out_us, trim_in_us),
        trim_in_us,
        bounded_duration_us
    );
    return {trim_in_us, trim_out_us};
}

qint64 clamp_preview_time_to_job_duration(const MainWindow::UiEncodeJob &job, const qint64 requested_time_us) {
    const qint64 bounded_duration_us = std::max<qint64>(job.duration_us, 0);
    return std::clamp<qint64>(requested_time_us, 0, bounded_duration_us);
}

void append_log_line_preserving_user_scroll(QPlainTextEdit *log_view, const QString &line) {
    if (log_view == nullptr) {
        return;
    }

    auto *vertical_scroll = log_view->verticalScrollBar();
    auto *horizontal_scroll = log_view->horizontalScrollBar();
    const int previous_vertical = vertical_scroll == nullptr ? 0 : vertical_scroll->value();
    const int previous_horizontal = horizontal_scroll == nullptr ? 0 : horizontal_scroll->value();
    const int previous_vertical_maximum = vertical_scroll == nullptr ? 0 : vertical_scroll->maximum();
    const bool follow_bottom =
        vertical_scroll == nullptr || previous_vertical >= previous_vertical_maximum - 2;

    QTextCursor cursor(log_view->document());
    cursor.movePosition(QTextCursor::End);
    if (!log_view->document()->isEmpty()) {
        cursor.insertBlock();
    }
    cursor.insertText(line);

    if (vertical_scroll != nullptr) {
        vertical_scroll->setValue(follow_bottom ? vertical_scroll->maximum() : previous_vertical);
    }
    if (horizontal_scroll != nullptr) {
        horizontal_scroll->setValue(previous_horizontal);
    }
}

void set_log_text_preserving_user_scroll(QPlainTextEdit *log_view, const QString &text) {
    if (log_view == nullptr) {
        return;
    }

    auto *vertical_scroll = log_view->verticalScrollBar();
    auto *horizontal_scroll = log_view->horizontalScrollBar();
    const int previous_vertical = vertical_scroll == nullptr ? 0 : vertical_scroll->value();
    const int previous_horizontal = horizontal_scroll == nullptr ? 0 : horizontal_scroll->value();
    const int previous_vertical_maximum = vertical_scroll == nullptr ? 0 : vertical_scroll->maximum();
    const bool follow_bottom =
        vertical_scroll == nullptr || previous_vertical >= previous_vertical_maximum - 2;

    const QSignalBlocker blocker(log_view);
    log_view->setPlainText(text);

    if (vertical_scroll != nullptr) {
        vertical_scroll->setValue(follow_bottom ? vertical_scroll->maximum() : previous_vertical);
    }
    if (horizontal_scroll != nullptr) {
        horizontal_scroll->setValue(previous_horizontal);
    }
}

}  // namespace

MainWindow::MainWindow(AppSettings::LoadResult settings)
    : app_settings_(std::move(settings.settings)),
      app_settings_path_(std::move(settings.config_path)) {
    namespace startup = utsure::app::startup;
    startup::checkpoint("QMainWindow base construction");

    setWindowTitle(QString("Utsure v%1")
                       .arg(to_qstring(utsure::core::BuildInfo::project_version())));
    resize(1240, 680);
    setMinimumSize(960, 500);
    setAcceptDrops(true);

    startup::checkpoint("MainWindow properties");
    setStyleSheet(R"(
QWidget {
    background: #0b0b0e;
    color: #e2e2e4;
}
QWidget[chromeTransparent="true"] {
    background: transparent;
}
QToolTip {
    background: #16161d;
    color: #f4f4f8;
    border: 1px solid #b241ff;
    padding: 4px 6px;
}
QFrame#ToolbarFrame,
QFrame#PanelFrame {
    background: #14141a;
    border: 1px solid #2a2a35;
    border-radius: 6px;
}
QFrame#ToolbarFrame {
    border-top: 2px solid #ffce2e;
}
QFrame#PreviewSurface {
    background: #050508;
    border: 1px solid #2a2a35;
    border-radius: 6px;
}
QWidget#SourceDropOverlay {
    background: rgba(6, 6, 9, 204);
}
QFrame#SourceDropOverlayCard {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 rgba(24, 24, 32, 248), stop:1 rgba(16, 16, 22, 244));
    border: 1px solid rgba(255, 206, 46, 110);
    border-radius: 24px;
}
QFrame#SourceDropOverlayIllustration {
    background: qradialgradient(cx:0.35, cy:0.3, radius:0.85, fx:0.3, fy:0.28, stop:0 rgba(199, 108, 255, 240), stop:1 rgba(255, 206, 46, 220));
    border: 1px solid rgba(255, 206, 46, 200);
    border-radius: 68px;
}
QLabel#SourceDropOverlayEyebrow {
    background: transparent;
    color: #ffce2e;
    font-weight: 800;
    letter-spacing: 1.6px;
}
QLabel#SourceDropOverlayIcon {
    background: transparent;
    color: #111111;
    font-weight: 900;
}
QLabel#SourceDropOverlayTitle {
    background: transparent;
    color: #f6f6fb;
    font-weight: 900;
}
QLabel#SourceDropOverlayBody {
    background: transparent;
    color: #bbbcc8;
}
QFrame#PreviewTransportBar {
    background: rgba(20, 20, 26, 232);
    border: 1px solid #4c4120;
    border-radius: 6px;
}
QWidget#PreviewTabCorner {
    background: transparent;
}
QLabel#BrandMark {
    min-width: 30px;
    min-height: 30px;
    max-width: 30px;
    max-height: 30px;
    background: transparent;
    border: none;
    padding: 0;
}
QLabel#BrandMark[logoFallback="true"] {
    border-radius: 6px;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #2c1044, stop:1 #b241ff);
    border: 1px solid #1b1225;
    color: #ffce2e;
    font-weight: 900;
}
QLabel#BrandName {
    color: #b241ff;
    font-weight: 900;
}
QLabel#BrandSubtitle,
QLabel#MutedNote,
QLabel#DetailLabel,
QLabel#PreviewContextLabel,
QLabel#TaskLogSummaryLabel {
    color: #8b8b99;
}
QToolButton[toolbarButton="true"] {
    background: #1e1e26;
    border: 1px solid #2a2a35;
    border-radius: 4px;
    padding: 0;
    color: #e2e2e4;
}
QToolButton[toolbarButton="true"][iconFallback="true"] {
    padding: 0 10px;
}
QToolButton[toolbarButton="true"]:hover,
QPushButton[browseButton="true"]:hover,
QPushButton#TimelineButton:hover,
QPushButton:hover {
    background: #2a2a35;
}
QToolButton[toolbarButton="true"]:pressed,
QPushButton#TimelineButton:pressed,
QPushButton:pressed {
    background: #31313c;
}
QToolButton[toolbarButton="true"]:checked,
QPushButton#TimelineButton:checked {
    background: #2b2234;
    border: 1px solid #5c3e7b;
}
QToolButton[toolbarButton="true"]:disabled,
QPushButton:disabled,
QLineEdit:disabled,
QComboBox:disabled,
QSpinBox:disabled,
QCheckBox:disabled {
    color: #6b6b79;
    border-color: #23232d;
}
QPushButton[browseButton="true"] {
    background: #ffce2e;
    border: 1px solid #cca524;
    border-radius: 3px;
    color: #111111;
    padding: 0;
}
QPushButton[browseButton="true"][iconFallback="true"] {
    padding: 0 8px;
}
QPushButton {
    background: #1e1e26;
    border: 1px solid #2a2a35;
    border-radius: 4px;
    color: #e2e2e4;
    min-height: 28px;
    padding: 0 10px;
}
QPushButton#TimelineButton {
    background: #1e1e26;
    border: 1px solid #2a2a35;
    border-radius: 4px;
    color: #ffce2e;
    min-height: 24px;
    padding: 0 7px;
}
QPushButton#TimelineButton:disabled {
    color: #ffce2e;
    border-color: #2a2a35;
}
QLineEdit,
QComboBox,
QSpinBox,
QPlainTextEdit {
    background: #0d0d12;
    border: 1px solid #3a3a48;
    border-radius: 4px;
    color: #e2e2e4;
}
QTableWidget {
    background: #14141a;
    color: #e2e2e4;
}
QScrollBar:vertical,
QScrollBar:horizontal {
    background: #111116;
    border: 1px solid #2a2a35;
    border-radius: 6px;
}
QScrollBar:vertical {
    width: 14px;
    margin: 0;
}
QScrollBar:horizontal {
    height: 14px;
    margin: 0;
}
QScrollBar::handle:vertical,
QScrollBar::handle:horizontal {
    background: #ffce2e;
    border: 1px solid #cca524;
    border-radius: 6px;
    min-height: 30px;
    min-width: 30px;
}
QScrollBar::handle:vertical:hover,
QScrollBar::handle:horizontal:hover {
    background: #ffd759;
}
QScrollBar::handle:vertical:pressed,
QScrollBar::handle:horizontal:pressed {
    background: #e0b321;
}
QScrollBar::add-line,
QScrollBar::sub-line {
    background: none;
    border: none;
    width: 0;
    height: 0;
}
QScrollBar::add-page,
QScrollBar::sub-page {
    background: transparent;
}
QLineEdit,
QComboBox,
QSpinBox {
    background: #0b0b0e;
    padding-right: 28px;
}
QLineEdit:focus,
QComboBox:focus,
QSpinBox:focus,
QPlainTextEdit:focus {
    border: 1px solid #b241ff;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 22px;
    border: none;
    border-left: 1px solid #2a2a35;
    background: #1a1a22;
    border-top-right-radius: 4px;
    border-bottom-right-radius: 4px;
}
QComboBox::down-arrow {
    image: url(:/icons/chevron-down.png);
    width: 10px;
    height: 10px;
}
QComboBox::down-arrow:on {
    top: 1px;
}
QSpinBox::up-button,
QSpinBox::down-button {
    subcontrol-origin: border;
    width: 18px;
    background: #1a1a22;
    border-left: 1px solid #2a2a35;
}
QSpinBox::up-button {
    subcontrol-position: top right;
    border-top-right-radius: 4px;
    border-bottom: 1px solid #2a2a35;
}
QSpinBox::down-button {
    subcontrol-position: bottom right;
    border-bottom-right-radius: 4px;
}
QSpinBox::up-arrow {
    image: url(:/icons/chevron-up.png);
    width: 8px;
    height: 8px;
}
QSpinBox::down-arrow {
    image: url(:/icons/chevron-down.png);
    width: 8px;
    height: 8px;
}
QComboBox QAbstractItemView {
    background: #16161d;
    border: 1px solid #3a3a48;
    selection-background-color: #2c163d;
    selection-color: #f4f4f8;
    color: #e2e2e4;
}
QTabWidget::pane {
    background: #14141a;
    border: 1px solid #2a2a35;
    border-radius: 4px;
}
QTableWidget#QueueTable {
    border: none;
    border-radius: 0;
    alternate-background-color: #191920;
    selection-background-color: #2c163d;
    selection-color: #f4f4f8;
    outline: 0;
}
QTableWidget#QueueTable::item {
    border: none;
}
QTableWidget#QueueTable::item:selected,
QTableWidget#QueueTable::item:selected:active,
QTableWidget#QueueTable::item:selected:!active {
    background: #2c163d;
    color: #f4f4f8;
}
QLineEdit,
QComboBox,
QSpinBox {
    min-height: 28px;
    padding: 4px 8px;
}
QCheckBox {
    spacing: 6px;
    background: transparent;
    color: #d8d8de;
}
QCheckBox::indicator {
    width: 14px;
    height: 14px;
    border-radius: 3px;
    border: 1px solid #3a3a48;
    background: #0b0b0e;
}
QCheckBox::indicator:checked {
    background: #ffce2e;
    border: 1px solid #ffce2e;
}
QGroupBox {
    background: #15151c;
    border: 1px solid #3a3a48;
    border-radius: 6px;
    margin-top: 6px;
    padding-top: 12px;
    font-weight: 700;
    color: #eeeef2;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 8px;
    padding: 0 4px;
}
QTabBar::tab {
    background: #111116;
    border: 1px solid #2a2a35;
    border-bottom: none;
    border-top-left-radius: 6px;
    border-top-right-radius: 6px;
    padding: 6px 10px;
    margin-right: 3px;
    color: #8b8b99;
}
QTabBar::tab:hover {
    background: #1a1a22;
}
QTabBar::tab:selected {
    background: #14141a;
    color: #ffffff;
    border-top: 2px solid #b241ff;
    padding-top: 5px;
}
QHeaderView::section {
    background: #1a1a22;
    color: #f1f1f4;
    border: none;
    border-bottom: 1px solid #2a2a35;
    padding: 6px;
    font-weight: 700;
}
QSplitter::handle {
    background: #1b1b23;
}
QSplitter::handle:horizontal {
    width: 6px;
}
QSplitter::handle:vertical {
    height: 6px;
}
QLabel#PreviewTitleLabel {
    color: #f4f4f8;
    font-weight: 900;
    letter-spacing: 0.7px;
}
QLabel#PreviewContextLabel {
    color: #8b8b99;
}
QLabel#PreviewTrimBadge,
QLabel#PreviewTimeBadge {
    border-radius: 10px;
    padding: 2px 6px;
}
QLabel#PreviewTrimBadge {
    background: #1a1a22;
    border: 1px solid #5d4b15;
    color: #ffce2e;
    font-weight: 700;
}
QLabel#PreviewTimeBadge {
    background: rgba(0, 0, 0, 180);
    color: #ffce2e;
    border: 1px solid rgba(255, 255, 255, 25);
}
)");

    startup::checkpoint("MainWindow stylesheet assignment");
    preview_audio_controller_ = new PreviewAudioController(this);
    startup::checkpoint("Preview audio controller");
    preview_renderer_controller_ = new PreviewFrameRendererController(this);
    startup::checkpoint("Preview frame controller");
    busy_spinner_timer_ = new QTimer(this);
    busy_spinner_timer_->setInterval(90);
    preview_playback_timer_ = new QTimer(this);
    preview_playback_timer_->setInterval(33);
    preview_playback_timer_->setTimerType(Qt::PreciseTimer);
    refresh_parallel_batch_summary();

    auto *central_widget = new QWidget(this);
    auto *root_layout = new QVBoxLayout(central_widget);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    auto *content_widget = new QWidget(central_widget);
    auto *content_layout = new QVBoxLayout(content_widget);
    content_layout->setContentsMargins(8, 8, 8, 8);
    content_layout->setSpacing(8);

    auto *toolbar_frame = new QFrame(content_widget);
    toolbar_frame->setObjectName("ToolbarFrame");
    auto *toolbar_layout = new QGridLayout(toolbar_frame);
    toolbar_layout->setContentsMargins(10, 8, 10, 8);
    toolbar_layout->setSpacing(6);
    toolbar_layout->setColumnStretch(0, 1);
    toolbar_layout->setColumnStretch(2, 1);

    add_button_ = create_toolbar_button(":/icons/add.png", "Add", "Add source jobs", toolbar_frame);
    remove_button_ = create_toolbar_button(":/icons/remove.png", "Remove", "Remove selected job", toolbar_frame);
    settings_button_ = create_toolbar_button(":/icons/settings.png", "Settings", "Settings", toolbar_frame);
    info_button_ = create_toolbar_button(":/icons/info.png", "Info", "Info", toolbar_frame);

    auto *toolbar_left_widget = new QWidget(toolbar_frame);
    toolbar_left_widget->setProperty("chromeTransparent", true);
    auto *toolbar_left_layout = new QHBoxLayout(toolbar_left_widget);
    toolbar_left_layout->setContentsMargins(0, 0, 0, 0);
    toolbar_left_layout->setSpacing(6);

    auto *toolbar_brand_widget = new QWidget(toolbar_frame);
    toolbar_brand_widget->setProperty("chromeTransparent", true);
    auto *brand_layout = new QHBoxLayout(toolbar_brand_widget);
    brand_layout->setContentsMargins(4, 0, 4, 0);
    brand_layout->setSpacing(8);

    auto *brand_mark = new QLabel(QString::fromUtf8(u8"\u5199"), toolbar_brand_widget);
    brand_mark->setObjectName("BrandMark");
    brand_mark->setAlignment(Qt::AlignCenter);
    QString brand_logo_failure_reason{};
    const QIcon brand_logo_icon = load_resource_icon(":/icons/logo.png", QSize(30, 30), &brand_logo_failure_reason);
    if (!brand_logo_icon.isNull()) {
        brand_mark->setPixmap(brand_logo_icon.pixmap(QSize(30, 30)));
        brand_mark->setText(QString{});
        brand_mark->setProperty("logoFallback", false);
    } else {
        brand_mark->setProperty("logoFallback", true);
        qWarning().noquote()
            << QString("Brand logo fallback active for ':/icons/logo.png': %1").arg(brand_logo_failure_reason);
    }
    if (brand_mark->property("logoFallback").toBool() && brand_mark->testAttribute(Qt::WA_WState_Polished)) {
        refresh_widget_style(brand_mark);
    }

    auto *brand_name = new QLabel("utsure", toolbar_brand_widget);
    brand_name->setObjectName("BrandName");
    brand_layout->addWidget(brand_mark);
    brand_layout->addWidget(brand_name);
    toolbar_left_layout->addWidget(add_button_);
    toolbar_left_layout->addWidget(remove_button_);
    toolbar_left_layout->addWidget(settings_button_);
    toolbar_left_layout->addWidget(info_button_);

    priority_combo_ = new QComboBox(toolbar_frame);
    priority_combo_->addItem("Low", static_cast<int>(utsure::core::job::EncodeJobProcessPriority::low));
    priority_combo_->addItem(
        "Below Normal",
        static_cast<int>(utsure::core::job::EncodeJobProcessPriority::below_normal)
    );
    priority_combo_->addItem("Normal", static_cast<int>(utsure::core::job::EncodeJobProcessPriority::normal));
    priority_combo_->addItem(
        "Above Normal",
        static_cast<int>(utsure::core::job::EncodeJobProcessPriority::above_normal)
    );
    priority_combo_->addItem("High", static_cast<int>(utsure::core::job::EncodeJobProcessPriority::high));
    priority_combo_->setCurrentIndex(priority_combo_->findData(
        static_cast<int>(utsure::core::job::EncodeJobProcessPriority::below_normal)
    ));
    priority_combo_->setMinimumWidth(148);
    priority_combo_->setToolTip("Change the active and next encode workers' priority.");

    parallel_button_ = new QToolButton(toolbar_frame);
    parallel_button_->setProperty("toolbarButton", true);
    parallel_button_->setCursor(Qt::PointingHandCursor);
    parallel_button_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    parallel_button_->setText("Parallel");
    parallel_button_->setCheckable(true);
    parallel_button_->setMinimumWidth(82);
    parallel_button_->setMaximumWidth(QWIDGETSIZE_MAX);
    parallel_button_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    parallel_button_->setFixedHeight(30);

    start_button_ = create_toolbar_button(":/icons/play.png", "Start", "Start checked jobs", toolbar_frame);
    stop_button_ = create_toolbar_button(":/icons/stop.png", "Stop", "Stop active jobs", toolbar_frame);
    auto *toolbar_right_widget = new QWidget(toolbar_frame);
    toolbar_right_widget->setProperty("chromeTransparent", true);
    auto *toolbar_right_layout = new QHBoxLayout(toolbar_right_widget);
    toolbar_right_layout->setContentsMargins(0, 0, 0, 0);
    toolbar_right_layout->setSpacing(6);
    toolbar_right_layout->addStretch(1);
    toolbar_right_layout->addWidget(parallel_button_);
    toolbar_right_layout->addWidget(priority_combo_);
    toolbar_right_layout->addWidget(start_button_);
    toolbar_right_layout->addWidget(stop_button_);

    toolbar_layout->addWidget(toolbar_left_widget, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);
    toolbar_layout->addWidget(toolbar_brand_widget, 0, 1, Qt::AlignCenter);
    toolbar_layout->addWidget(toolbar_right_widget, 0, 2, Qt::AlignRight | Qt::AlignVCenter);
    content_layout->addWidget(toolbar_frame);

    auto *body_splitter = new QSplitter(Qt::Vertical, content_widget);
    body_splitter->setChildrenCollapsible(false);

    auto *top_section = new QWidget(body_splitter);
    top_section->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *top_section_layout = new QVBoxLayout(top_section);
    top_section_layout->setContentsMargins(0, 0, 0, 0);
    top_section_layout->setSpacing(6);

    auto *queue_row = new QWidget(top_section);
    queue_row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *queue_row_layout = new QHBoxLayout(queue_row);
    queue_row_layout->setContentsMargins(0, 0, 0, 0);
    queue_row_layout->setSpacing(8);

    auto *queue_frame = new QFrame(queue_row);
    queue_frame->setObjectName("PanelFrame");
    queue_frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *queue_frame_layout = new QVBoxLayout(queue_frame);
    queue_frame_layout->setContentsMargins(6, 4, 6, 4);

    queue_table_ = new QTableWidget(queue_frame);
    queue_table_->setObjectName("QueueTable");
    queue_table_->setItemDelegate(new QueueSelectionDelegate(queue_table_));
    queue_table_->setColumnCount(6);
    queue_table_->setHorizontalHeaderLabels(QStringList{
        "File",
        "Type",
        "Status",
        "EFPS",
        "Speed",
        "Output"
    });
    queue_table_->verticalHeader()->setVisible(false);
    queue_table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    queue_table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    queue_table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    queue_table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    queue_table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    queue_table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    queue_table_->setColumnWidth(1, 78);
    queue_table_->setColumnWidth(2, 94);
    queue_table_->setColumnWidth(3, 64);
    queue_table_->setColumnWidth(4, 72);
    queue_table_->setColumnWidth(5, 180);
    queue_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    queue_table_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    queue_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    queue_table_->setDragEnabled(true);
    queue_table_->setAcceptDrops(true);
    queue_table_->setDropIndicatorShown(true);
    queue_table_->setDragDropMode(QAbstractItemView::InternalMove);
    queue_table_->setDragDropOverwriteMode(false);
    queue_table_->setShowGrid(false);
    queue_table_->setAlternatingRowColors(true);
    queue_table_->setFrameShape(QFrame::NoFrame);
    queue_table_->setFocusPolicy(Qt::NoFocus);
    queue_table_->setMinimumHeight(0);
    queue_table_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    queue_table_->horizontalHeader()->setHighlightSections(false);
    queue_table_->verticalHeader()->setDefaultSectionSize(24);
    queue_table_->setTextElideMode(Qt::ElideMiddle);
    queue_table_->setWordWrap(false);
    queue_table_->setContextMenuPolicy(Qt::CustomContextMenu);
    queue_frame_layout->addWidget(queue_table_, 1);

    auto *details_frame = new QFrame(queue_row);
    details_frame->setObjectName("PanelFrame");
    details_frame->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    details_frame->setMinimumWidth(230);
    auto *details_layout = new QFormLayout(details_frame);
    details_layout->setContentsMargins(8, 8, 8, 8);
    details_layout->setHorizontalSpacing(8);
    details_layout->setVerticalSpacing(4);

    const auto make_detail_label = [details_frame]() {
        auto *label = new QLabel("--", details_frame);
        label->setWordWrap(true);
        return label;
    };

    detail_status_value_ = make_detail_label();
    detail_elapsed_value_ = make_detail_label();
    detail_remaining_value_ = make_detail_label();
    detail_efps_value_ = make_detail_label();
    detail_speed_value_ = make_detail_label();
    detail_input_size_value_ = make_detail_label();
    detail_output_size_value_ = make_detail_label();
    detail_timeline_value_ = make_detail_label();

    const auto make_detail_name = [details_frame](const QString &text) {
        auto *label = new QLabel(text, details_frame);
        label->setObjectName("DetailLabel");
        return label;
    };

    details_layout->addRow(make_detail_name("Status"), detail_status_value_);
    details_layout->addRow(make_detail_name("Elapsed"), detail_elapsed_value_);
    details_layout->addRow(make_detail_name("Remaining"), detail_remaining_value_);
    details_layout->addRow(make_detail_name("EFPS"), detail_efps_value_);
    details_layout->addRow(make_detail_name("Speed"), detail_speed_value_);
    details_layout->addRow(make_detail_name("Input Size"), detail_input_size_value_);
    details_layout->addRow(make_detail_name("Output Size"), detail_output_size_value_);
    details_layout->addRow(make_detail_name("Timeline"), detail_timeline_value_);

    queue_row_layout->addWidget(queue_frame, 6);
    queue_row_layout->addWidget(details_frame, 2);
    top_section_layout->addWidget(queue_row, 1);

    auto *output_frame = new QFrame(top_section);
    output_frame->setObjectName("PanelFrame");
    auto *output_layout = new QVBoxLayout(output_frame);
    output_layout->setContentsMargins(8, 5, 8, 5);
    output_layout->setSpacing(3);

    auto *output_row = new QHBoxLayout();
    output_row->setContentsMargins(0, 0, 0, 0);
    output_row->setSpacing(8);

    auto *output_label = new QLabel("Output", output_frame);
    output_label->setMinimumWidth(52);
    output_name_text_edit_ = new QLineEdit(output_frame);
    output_name_text_edit_->setPlaceholderText("Custom text, no brackets");
    output_name_text_edit_->setClearButtonEnabled(true);
    output_name_text_edit_->setToolTip(
        "Used only for the generated default file name. Leave empty to omit the bracketed prefix. "
        "Press Enter to edit the next queued file."
    );
    output_path_edit_ = new QLineEdit(output_frame);
    output_path_edit_->setPlaceholderText("Output path");
    output_auto_button_ = new QPushButton("Auto", output_frame);
    output_auto_button_->setToolTip("Restore the generated default output path");
    output_auto_button_->setCursor(Qt::PointingHandCursor);
    output_browse_button_ = new QPushButton(output_frame);
    output_browse_button_->setProperty("browseButton", true);
    apply_icon_or_text(output_browse_button_, ":/icons/browse.png", "...", QSize(15, 15), 30, 30, false);
    same_as_input_check_ = new QCheckBox("Same as input", output_frame);
    same_as_input_check_->setCursor(Qt::PointingHandCursor);

    output_row->addWidget(output_label);
    output_row->addWidget(output_name_text_edit_, 2);
    output_row->addWidget(output_path_edit_, 3);
    output_row->addWidget(output_auto_button_);
    output_row->addWidget(output_browse_button_);
    output_row->addWidget(same_as_input_check_);
    output_layout->addLayout(output_row);

    top_section_layout->addWidget(output_frame);

    auto *content_splitter = new QSplitter(Qt::Horizontal, body_splitter);
    content_splitter->setChildrenCollapsible(false);
    editor_tabs_ = new QTabWidget(content_splitter);
    editor_tabs_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *profile_corner = new QWidget(editor_tabs_);
    auto *profile_corner_layout = new QHBoxLayout(profile_corner);
    profile_corner_layout->setContentsMargins(0, 0, 0, 0);
    profile_corner_layout->setSpacing(6);
    auto *profile_label = new QLabel("Profiles", profile_corner);
    profile_combo_ = new QComboBox(profile_corner);
    profile_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    profile_combo_->setMinimumContentsLength(18);
    profile_combo_->setContextMenuPolicy(Qt::CustomContextMenu);
    profile_combo_->setToolTip("Select a saved profile, or right-click an active saved profile to update, rename, or remove it.");
    profile_corner_layout->addWidget(profile_label);
    profile_corner_layout->addWidget(profile_combo_);
    editor_tabs_->setCornerWidget(profile_corner, Qt::TopRightCorner);

    startup::checkpoint("Window shell, toolbar, queue, and output widgets");
    auto *main_tab_content = new QWidget(editor_tabs_);
    auto *main_tab_layout = new QVBoxLayout(main_tab_content);
    main_tab_layout->setContentsMargins(8, 8, 8, 8);
    main_tab_layout->setSpacing(8);

    auto *subtitle_group = new QGroupBox("Subtitle", main_tab_content);
    auto *subtitle_layout = new QGridLayout(subtitle_group);
    subtitle_enable_check_ = new QCheckBox("Enable subtitle burn-in", subtitle_group);
    auto *subtitle_path_row = new QWidget(subtitle_group);
    auto *subtitle_path_layout = new QHBoxLayout(subtitle_path_row);
    subtitle_path_layout->setContentsMargins(0, 0, 0, 0);
    subtitle_path_layout->setSpacing(8);
    subtitle_path_edit_ = new QLineEdit(subtitle_path_row);
    subtitle_path_edit_->setPlaceholderText("Automatic or manual subtitle file");
    subtitle_auto_button_ = new QPushButton("Auto", subtitle_path_row);
    subtitle_auto_button_->setToolTip("Restore automatic subtitle selection");
    subtitle_auto_button_->setCursor(Qt::PointingHandCursor);
    subtitle_browse_button_ = new QPushButton(subtitle_path_row);
    subtitle_browse_button_->setProperty("browseButton", true);
    subtitle_browse_button_->setToolTip("Choose subtitle file");
    subtitle_browse_button_->setCursor(Qt::PointingHandCursor);
    apply_icon_or_text(subtitle_browse_button_, ":/icons/browse.png", "...", QSize(15, 15), 30, 30, false);
    subtitle_path_layout->addWidget(subtitle_path_edit_, 1);
    subtitle_path_layout->addWidget(subtitle_auto_button_);
    subtitle_path_layout->addWidget(subtitle_browse_button_);
    auto *subtitle_note = new QLabel(
        "Automatic selection checks only the source folder for an exact stem match or an exact '.fx' subtitle variant.",
        subtitle_group
    );
    subtitle_note->setObjectName("MutedNote");
    subtitle_note->setWordWrap(true);
    subtitle_layout->addWidget(subtitle_enable_check_, 0, 0, 1, 2);
    subtitle_layout->addWidget(new QLabel("Subtitle file", subtitle_group), 1, 0);
    subtitle_layout->addWidget(subtitle_path_row, 1, 1);
    subtitle_layout->addWidget(subtitle_note, 2, 0, 1, 2);
    main_tab_layout->addWidget(subtitle_group);

    auto *intro_group = new QGroupBox("Intro", main_tab_content);
    auto *intro_layout = new QGridLayout(intro_group);
    intro_enable_check_ = new QCheckBox("Enable intro clip", intro_group);
    intro_enable_check_->setChecked(app_settings_.intro_enabled);
    const auto intro_row = create_path_field(intro_group, "Optional intro media", "Choose intro media");
    intro_path_edit_ = intro_row.line_edit;
    intro_path_edit_->setText(app_settings_.last_intro_path);
    intro_browse_button_ = intro_row.browse_button;
    intro_music_check_ = new QCheckBox("Use separate intro music", intro_group);
    const auto intro_music_row = create_path_field(intro_group, "Optional intro music", "Choose intro music");
    intro_music_path_edit_ = intro_music_row.line_edit;
    intro_music_browse_button_ = intro_music_row.browse_button;
    auto *intro_note = new QLabel("Only meaningful when the intro asset itself has no audio.", intro_group);
    intro_note->setObjectName("MutedNote");
    intro_note->setWordWrap(true);
    intro_layout->addWidget(intro_enable_check_, 0, 0, 1, 2);
    intro_layout->addWidget(new QLabel("Intro media", intro_group), 1, 0);
    intro_layout->addWidget(intro_row.container, 1, 1);
    intro_layout->addWidget(intro_music_check_, 2, 0, 1, 2);
    intro_layout->addWidget(new QLabel("Intro music", intro_group), 3, 0);
    intro_layout->addWidget(intro_music_row.container, 3, 1);
    intro_layout->addWidget(intro_note, 4, 0, 1, 2);
    main_tab_layout->addWidget(intro_group);

    auto *endcard_group = new QGroupBox("EndCard", main_tab_content);
    auto *endcard_layout = new QGridLayout(endcard_group);
    endcard_enable_check_ = new QCheckBox("Enable endcard clip", endcard_group);
    endcard_enable_check_->setChecked(app_settings_.outro_enabled);
    const auto endcard_row = create_path_field(endcard_group, "Optional endcard media", "Choose endcard media");
    endcard_path_edit_ = endcard_row.line_edit;
    endcard_path_edit_->setText(app_settings_.last_outro_path);
    endcard_browse_button_ = endcard_row.browse_button;
    endcard_music_check_ = new QCheckBox("Use separate endcard music", endcard_group);
    const auto endcard_music_row = create_path_field(endcard_group, "Optional endcard music", "Choose endcard music");
    endcard_music_path_edit_ = endcard_music_row.line_edit;
    endcard_music_browse_button_ = endcard_music_row.browse_button;
    auto *endcard_note = new QLabel("Only meaningful when the endcard asset itself has no audio.", endcard_group);
    endcard_note->setObjectName("MutedNote");
    endcard_note->setWordWrap(true);
    endcard_layout->addWidget(endcard_enable_check_, 0, 0, 1, 2);
    endcard_layout->addWidget(new QLabel("Endcard media", endcard_group), 1, 0);
    endcard_layout->addWidget(endcard_row.container, 1, 1);
    endcard_layout->addWidget(endcard_music_check_, 2, 0, 1, 2);
    endcard_layout->addWidget(new QLabel("Endcard music", endcard_group), 3, 0);
    endcard_layout->addWidget(endcard_music_row.container, 3, 1);
    endcard_layout->addWidget(endcard_note, 4, 0, 1, 2);
    main_tab_layout->addWidget(endcard_group);

    auto *main_tab_note = new QLabel(
        "Timeline trim applies only to the main source. Thumbnail pre-roll, intro, and endcard sit outside that trim range.",
        main_tab_content
    );
    main_tab_note->setObjectName("MutedNote");
    main_tab_note->setWordWrap(true);
    main_tab_layout->addWidget(main_tab_note);
    main_tab_layout->addStretch(1);
    editor_tabs_->addTab(wrap_in_scroll_area(main_tab_content, editor_tabs_), "Main");

    startup::checkpoint("Main tab");
    encode_tab_page_ = new QWidget(editor_tabs_);
    special_tab_page_ = new QWidget(editor_tabs_);
    editor_tabs_->addTab(encode_tab_page_, "Encode");
    editor_tabs_->addTab(special_tab_page_, "Special");
    logs_tab_ = new QWidget(editor_tabs_);
    editor_tabs_->addTab(logs_tab_, "Logs");
    connect(editor_tabs_, &QTabWidget::currentChanged, this, [this] {
        const auto *page = editor_tabs_->currentWidget();
        if (page == encode_tab_page_ && video_codec_combo_ == nullptr && is_valid_job_index(selected_job_index_)) {
            build_encode_tab();
            load_selected_job_into_editor();
            return;
        }
        if (page == special_tab_page_ && thumbnail_enable_check_ == nullptr && is_valid_job_index(selected_job_index_)) {
            build_special_tab();
            load_selected_job_into_editor();
            return;
        }
        if (page != logs_tab_ || session_log_view_ != nullptr) {
            return;
        }
        auto *layout = new QVBoxLayout(logs_tab_);
        layout->setContentsMargins(8, 8, 8, 8);
        session_log_view_ = new QPlainTextEdit(logs_tab_);
        session_log_view_->setReadOnly(true);
        session_log_view_->setLineWrapMode(QPlainTextEdit::NoWrap);
        layout->addWidget(session_log_view_);
        refresh_session_log_view();
    });

    startup::checkpoint("Secondary tab placeholders and Logs");
    auto *right_tabs = new QTabWidget(content_splitter);
    right_tabs->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *preview_corner_widget = new QWidget(right_tabs);
    preview_corner_widget->setObjectName("PreviewTabCorner");
    auto *preview_corner_layout = new QHBoxLayout(preview_corner_widget);
    preview_corner_layout->setContentsMargins(0, 0, 0, 0);
    preview_corner_layout->setSpacing(8);
    preview_time_badge_ = new QLabel("00:00:00.000", preview_corner_widget);
    preview_time_badge_->setObjectName("PreviewTimeBadge");
    preview_time_badge_->setCursor(Qt::PointingHandCursor);
    preview_time_badge_->setToolTip("Double-click or right-click to jump to a timecode or frame.");
    current_time_value_ = preview_time_badge_;
    preview_enabled_check_ = new QCheckBox("Preview", preview_corner_widget);
    preview_enabled_check_->setCursor(Qt::PointingHandCursor);
    preview_corner_layout->addStretch(1);
    preview_corner_layout->addWidget(preview_time_badge_);
    preview_corner_layout->addWidget(preview_enabled_check_);
    right_tabs->setCornerWidget(preview_corner_widget, Qt::TopRightCorner);

    auto *preview_tab = new QWidget(right_tabs);
    auto *preview_tab_layout = new QVBoxLayout(preview_tab);
    preview_tab_layout->setContentsMargins(4, 4, 4, 4);
    preview_tab_layout->setSpacing(4);

    auto *preview_surface = new QFrame(preview_tab);
    preview_surface->setObjectName("PreviewSurface");
    preview_surface->setMinimumHeight(280);
    preview_surface->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *preview_surface_layout = new QVBoxLayout(preview_surface);
    preview_surface_layout->setContentsMargins(0, 0, 0, 0);
    preview_surface_layout->setSpacing(0);
    preview_surface_widget_ = new PreviewSurfaceWidget(preview_surface);
    preview_surface_layout->addWidget(preview_surface_widget_, 1);

    trim_in_value_ = new QLabel("IN=00:00:00.000", preview_surface_widget_);
    trim_in_value_->setObjectName("PreviewTrimBadge");
    trim_out_value_ = new QLabel("OUT=00:00:00.000", preview_surface_widget_);
    trim_out_value_->setObjectName("PreviewTrimBadge");

    preview_controls_panel_ = new QFrame(preview_surface_widget_);
    preview_controls_panel_->setObjectName("PreviewTransportBar");
    preview_controls_panel_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto *preview_controls_layout = new QVBoxLayout(preview_controls_panel_);
    preview_controls_layout->setContentsMargins(8, 6, 8, 6);
    preview_controls_layout->setSpacing(6);

    trim_timeline_widget_ = new TrimTimelineWidget(preview_controls_panel_);
    trim_timeline_widget_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    preview_controls_layout->addWidget(trim_timeline_widget_);

    auto *timeline_controls_container = new QWidget(preview_controls_panel_);
    auto *timeline_controls = new QHBoxLayout(timeline_controls_container);
    timeline_controls->setContentsMargins(0, 0, 0, 0);
    timeline_controls->setSpacing(4);

    preview_play_pause_button_ = new QPushButton(timeline_controls_container);
    preview_play_pause_button_->setObjectName("TimelineButton");
    preview_play_pause_button_->setCursor(Qt::PointingHandCursor);
    preview_play_pause_button_->setFocusPolicy(Qt::NoFocus);
    preview_play_pause_button_->setToolTip("Play preview");
    apply_icon_or_text(preview_play_pause_button_, ":/icons/play.png", "Play", QSize(15, 15), 30, 24, false);

    preview_stop_button_ = new QPushButton(timeline_controls_container);
    preview_stop_button_->setObjectName("TimelineButton");
    preview_stop_button_->setCursor(Qt::PointingHandCursor);
    preview_stop_button_->setFocusPolicy(Qt::NoFocus);
    preview_stop_button_->setToolTip("Stop preview and return to trim in");
    apply_icon_or_text(preview_stop_button_, ":/icons/stop.png", "Stop", QSize(15, 15), 30, 24, false);

    frame_back_button_ = new QPushButton(timeline_controls_container);
    frame_back_button_->setObjectName("TimelineButton");
    frame_back_button_->setCursor(Qt::PointingHandCursor);
    frame_back_button_->setFocusPolicy(Qt::NoFocus);
    frame_back_button_->setToolTip("Previous frame");
    apply_icon_or_text(frame_back_button_, ":/icons/frame-back.png", "<", QSize(14, 14), 30, 24, false);
    frame_back_button_->hide();
    frame_forward_button_ = new QPushButton(timeline_controls_container);
    frame_forward_button_->setObjectName("TimelineButton");
    frame_forward_button_->setCursor(Qt::PointingHandCursor);
    frame_forward_button_->setFocusPolicy(Qt::NoFocus);
    frame_forward_button_->setToolTip("Next frame");
    apply_icon_or_text(frame_forward_button_, ":/icons/frame-forward.png", ">", QSize(14, 14), 30, 24, false);
    frame_forward_button_->hide();
    set_in_button_ = new QPushButton(timeline_controls_container);
    set_in_button_->setObjectName("TimelineButton");
    set_in_button_->setCursor(Qt::PointingHandCursor);
    set_in_button_->setFocusPolicy(Qt::NoFocus);
    set_in_button_->setToolTip("Set trim in to the current preview time");
    apply_icon_or_text(set_in_button_, ":/icons/set-in.png", "Set IN", QSize(15, 15), 34, 24, true);
    set_out_button_ = new QPushButton(timeline_controls_container);
    set_out_button_->setObjectName("TimelineButton");
    set_out_button_->setCursor(Qt::PointingHandCursor);
    set_out_button_->setFocusPolicy(Qt::NoFocus);
    set_out_button_->setToolTip("Set trim out to the current preview time");
    apply_icon_or_text(set_out_button_, ":/icons/set-out.png", "Set OUT", QSize(15, 15), 34, 24, true);
    jump_in_button_ = new QPushButton(timeline_controls_container);
    jump_in_button_->setObjectName("TimelineButton");
    jump_in_button_->setCursor(Qt::PointingHandCursor);
    jump_in_button_->setFocusPolicy(Qt::NoFocus);
    jump_in_button_->setToolTip("Jump preview to trim in");
    apply_icon_or_text(jump_in_button_, ":/icons/jump-in.png", "To IN", QSize(15, 15), 36, 24, true);
    jump_out_button_ = new QPushButton(timeline_controls_container);
    jump_out_button_->setObjectName("TimelineButton");
    jump_out_button_->setCursor(Qt::PointingHandCursor);
    jump_out_button_->setFocusPolicy(Qt::NoFocus);
    jump_out_button_->setToolTip("Jump preview to trim out");
    apply_icon_or_text(jump_out_button_, ":/icons/jump-out.png", "To OUT", QSize(15, 15), 36, 24, true);
    timeline_controls->addWidget(preview_play_pause_button_);
    timeline_controls->addWidget(preview_stop_button_);
    timeline_controls->addWidget(jump_in_button_);
    timeline_controls->addWidget(set_in_button_);
    timeline_controls->addWidget(set_out_button_);
    timeline_controls->addWidget(jump_out_button_);
    timeline_controls->addStretch(1);
    timeline_controls->addWidget(trim_in_value_);
    timeline_controls->addWidget(trim_out_value_);
    preview_controls_layout->addWidget(timeline_controls_container);
    preview_controls_panel_->setFixedHeight(74);
    preview_controls_panel_->hide();

    preview_tab_layout->addWidget(preview_surface, 1);

    preview_surface_widget_->installEventFilter(this);
    preview_controls_panel_->installEventFilter(this);
    preview_time_badge_->installEventFilter(this);
    right_tabs->addTab(preview_tab, "Preview");

    auto *task_log_tab = new QWidget(right_tabs);
    right_tabs->addTab(task_log_tab, "Task Log");
    connect(right_tabs, &QTabWidget::currentChanged, this, [this, right_tabs, task_log_tab] {
        if (right_tabs->currentWidget() != task_log_tab || task_log_view_ != nullptr) {
            return;
        }
        auto *layout = new QVBoxLayout(task_log_tab);
        layout->setContentsMargins(8, 8, 8, 8);
        task_log_summary_label_ = new QLabel(task_log_tab);
        task_log_summary_label_->setObjectName("TaskLogSummaryLabel");
        task_log_summary_label_->setWordWrap(true);
        task_log_view_ = new QPlainTextEdit(task_log_tab);
        task_log_view_->setReadOnly(true);
        task_log_view_->setLineWrapMode(QPlainTextEdit::NoWrap);
        layout->addWidget(task_log_summary_label_);
        layout->addWidget(task_log_view_, 1);
        refresh_task_log_view();
    });
    connect(right_tabs, &QTabWidget::currentChanged, this, [this](const int index) {
        if (preview_time_badge_ != nullptr) {
            preview_time_badge_->setVisible(index == 0);
        }
    });
    preview_time_badge_->setVisible(right_tabs->currentIndex() == 0);

    content_splitter->addWidget(editor_tabs_);
    content_splitter->addWidget(right_tabs);
    content_splitter->setStretchFactor(0, 4);
    content_splitter->setStretchFactor(1, 5);

    body_splitter->addWidget(top_section);
    body_splitter->addWidget(content_splitter);
    body_splitter->setStretchFactor(0, 3);
    body_splitter->setStretchFactor(1, 7);
    content_layout->addWidget(body_splitter, 1);

    root_layout->addWidget(content_widget, 1);
    setCentralWidget(central_widget);

    body_splitter->setSizes(QList<int>{160, 410});
    content_splitter->setSizes(QList<int>{560, 680});
    QTimer::singleShot(0, this, [this] {
        apply_native_caption_accent(this);
    });

    startup::checkpoint("Preview and Task Log tabs and layout");
    connect(
        preview_renderer_controller_,
        &PreviewFrameRendererController::preview_loading,
        this,
        &MainWindow::handle_preview_loading
    );
    connect(
        preview_renderer_controller_,
        &PreviewFrameRendererController::preview_ready,
        this,
        &MainWindow::handle_preview_ready
    );
    connect(
        preview_renderer_controller_,
        &PreviewFrameRendererController::preview_failed,
        this,
        &MainWindow::handle_preview_failed
    );
    connect(preview_audio_controller_, &PreviewAudioController::preview_audio_failed, this, [this](const QString &detail) {
        append_session_log(QString("[warning] Preview audio: %1").arg(detail));
    });
    connect(preview_surface_widget_, &PreviewSurfaceWidget::surface_clicked, this, &MainWindow::handle_preview_surface_clicked);
    connect(preview_surface_widget_, &PreviewSurfaceWidget::frame_step_requested, this, &MainWindow::step_selected_job_frame);
    connect(preview_play_pause_button_, &QPushButton::clicked, this, &MainWindow::handle_preview_play_pause_requested);
    connect(preview_stop_button_, &QPushButton::clicked, this, &MainWindow::handle_preview_stop_requested);
    connect(busy_spinner_timer_, &QTimer::timeout, this, &MainWindow::advance_busy_spinner);
    connect(preview_playback_timer_, &QTimer::timeout, this, &MainWindow::handle_preview_playback_tick);

    connect(add_button_, &QToolButton::clicked, this, &MainWindow::add_source_jobs);
    connect(remove_button_, &QToolButton::clicked, this, &MainWindow::remove_selected_job);
    connect(settings_button_, &QToolButton::clicked, this, &MainWindow::show_settings_dialog);
    connect(info_button_, &QToolButton::clicked, this, &MainWindow::show_info_dialog);
    connect(parallel_button_, &QToolButton::clicked, this, &MainWindow::show_parallel_settings_dialog);
    connect(
        priority_combo_,
        qOverload<int>(&QComboBox::currentIndexChanged),
        this,
        &MainWindow::handle_worker_priority_changed
    );
    connect(profile_combo_, qOverload<int>(&QComboBox::activated), this, &MainWindow::handle_profile_combo_activated);
    connect(profile_combo_, &QComboBox::customContextMenuRequested, this, &MainWindow::show_profile_context_menu);
    connect(start_button_, &QToolButton::clicked, this, &MainWindow::start_encode_queue);
    connect(stop_button_, &QToolButton::clicked, this, &MainWindow::stop_encode_queue);
    connect(same_as_input_check_, &QCheckBox::toggled, this, &MainWindow::handle_same_as_input_toggled);
    connect(preview_enabled_check_, &QCheckBox::toggled, this, &MainWindow::handle_preview_toggled);

    connect(output_auto_button_, &QPushButton::clicked, this, &MainWindow::restore_selected_job_auto_output_path);
    connect(output_browse_button_, &QPushButton::clicked, this, &MainWindow::choose_output_path);
    connect(subtitle_auto_button_, &QPushButton::clicked, this, &MainWindow::restore_selected_job_auto_subtitle_selection);
    connect(subtitle_browse_button_, &QPushButton::clicked, this, &MainWindow::choose_subtitle_file);
    connect(intro_browse_button_, &QPushButton::clicked, this, &MainWindow::choose_intro_clip);
    connect(intro_music_browse_button_, &QPushButton::clicked, this, &MainWindow::choose_intro_music_file);
    connect(endcard_browse_button_, &QPushButton::clicked, this, &MainWindow::choose_endcard_clip);
    connect(endcard_music_browse_button_, &QPushButton::clicked, this, &MainWindow::choose_endcard_music_file);
    connect(queue_table_, &QTableWidget::itemChanged, this, &MainWindow::handle_queue_item_changed);
    connect(queue_table_, &QTableWidget::itemSelectionChanged, this, &MainWindow::handle_queue_selection_changed);
    connect(queue_table_, &QTableWidget::customContextMenuRequested, this, &MainWindow::show_queue_context_menu);
    connect(
        queue_table_->model(),
        &QAbstractItemModel::rowsMoved,
        this,
        &MainWindow::handle_queue_rows_moved
    );

    const auto bind_editor_change = [this]() {
        sync_selected_job_from_editor();
    };
    connect(output_name_text_edit_, &QLineEdit::textChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
    connect(output_name_text_edit_, &QLineEdit::returnPressed, this, [this]() {
        // textChanged already commits edits, including intentional batch edits.
        // Advance in visible queue order and collapse any multi-selection.
        if (loading_selected_job_ || queue_run_active_ || queue_start_planning_active_ ||
            !output_name_text_edit_->isEnabled() || !is_valid_job_index(selected_job_index_)) {
            return;
        }

        const int next = selected_job_index_ + 1;
        if (!is_valid_job_index(next) || next >= queue_table_->rowCount()) {
            return;
        }

        {
            const QSignalBlocker blocker(queue_table_);
            queue_table_->setCurrentCell(next, 0, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
        select_job(next);
        if (auto *item = queue_table_->item(next, 0); item != nullptr) {
            queue_table_->scrollToItem(item);
        }
        if (output_name_text_edit_->isEnabled()) {
            output_name_text_edit_->setFocus(Qt::OtherFocusReason);
            output_name_text_edit_->selectAll();
        }
    });
    connect(output_path_edit_, &QLineEdit::textEdited, this, [this](const QString &) {
        if (!is_valid_job_index(selected_job_index_)) {
            return;
        }

        auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
        job.output_path_manual_override = true;
        job.output_path_is_auto = false;
    });
    connect(output_path_edit_, &QLineEdit::textChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
    connect(subtitle_enable_check_, &QCheckBox::clicked, this, [this](bool) {
        if (!is_valid_job_index(selected_job_index_)) {
            return;
        }

        jobs_[static_cast<std::size_t>(selected_job_index_)].subtitle_manual_override = true;
    });
    connect(subtitle_path_edit_, &QLineEdit::textEdited, this, [this](const QString &) {
        if (!is_valid_job_index(selected_job_index_)) {
            return;
        }

        jobs_[static_cast<std::size_t>(selected_job_index_)].subtitle_manual_override = true;
    });
    connect(subtitle_enable_check_, &QCheckBox::toggled, this, [bind_editor_change](bool) { bind_editor_change(); });
    connect(subtitle_path_edit_, &QLineEdit::textChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
    connect(intro_enable_check_, &QCheckBox::toggled, this, [this, bind_editor_change](bool) {
        bind_editor_change();
        persist_intro_outro_settings_from_editor();
    });
    connect(intro_path_edit_, &QLineEdit::textChanged, this, [this, bind_editor_change](const QString &) {
        bind_editor_change();
        persist_intro_outro_settings_from_editor();
    });
    connect(intro_music_check_, &QCheckBox::toggled, this, [bind_editor_change](bool) { bind_editor_change(); });
    connect(intro_music_path_edit_, &QLineEdit::textChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
    connect(endcard_enable_check_, &QCheckBox::toggled, this, [this, bind_editor_change](bool) {
        bind_editor_change();
        persist_intro_outro_settings_from_editor();
    });
    connect(endcard_path_edit_, &QLineEdit::textChanged, this, [this, bind_editor_change](const QString &) {
        bind_editor_change();
        persist_intro_outro_settings_from_editor();
    });
    connect(endcard_music_check_, &QCheckBox::toggled, this, [bind_editor_change](bool) { bind_editor_change(); });
    connect(endcard_music_path_edit_, &QLineEdit::textChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
    connect(frame_back_button_, &QPushButton::clicked, this, [this]() { step_selected_job_frame(-1); });
    connect(frame_forward_button_, &QPushButton::clicked, this, [this]() { step_selected_job_frame(1); });
    connect(set_in_button_, &QPushButton::clicked, this, &MainWindow::set_selected_job_trim_in);
    connect(set_out_button_, &QPushButton::clicked, this, &MainWindow::set_selected_job_trim_out);
    connect(jump_in_button_, &QPushButton::clicked, this, &MainWindow::jump_selected_job_to_in);
    connect(jump_out_button_, &QPushButton::clicked, this, &MainWindow::jump_selected_job_to_out);
    connect(trim_timeline_widget_, &TrimTimelineWidget::seek_requested, this, &MainWindow::handle_timeline_seek);

    startup::checkpoint("MainWindow signal connections");
    append_session_log(QString("[info] Settings file: %1").arg(QDir::toNativeSeparators(app_settings_path_)));
    if (!settings.warning.trimmed().isEmpty()) {
        append_session_log("[warning] " + settings.warning);
    }
    refresh_all_views();
    startup::checkpoint("Initial view refresh");
}

void MainWindow::build_encode_tab() {
    auto *encode_tab_content = new QWidget();
    auto *encode_tab_layout = new QVBoxLayout(encode_tab_content);
    encode_tab_layout->setContentsMargins(8, 8, 8, 8);
    encode_tab_layout->setSpacing(8);

    auto *encode_settings_row = new QHBoxLayout();
    encode_settings_row->setContentsMargins(0, 0, 0, 0);
    encode_settings_row->setSpacing(8);

    auto *video_group = new QGroupBox("Video", encode_tab_content);
    auto *video_layout = new QFormLayout(video_group);
    video_codec_combo_ = new QComboBox(video_group);
    video_codec_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    video_codec_combo_->setMinimumContentsLength(18);
    video_codec_combo_->addItem("H.265", static_cast<int>(utsure::core::media::OutputVideoCodec::h265));
    video_codec_combo_->addItem("H.264", static_cast<int>(utsure::core::media::OutputVideoCodec::h264));
    resize_preset_combo_ = new QComboBox(video_group);
    resize_preset_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    resize_preset_combo_->setMinimumContentsLength(18);
    resize_preset_combo_->addItem("Source", 0);
    resize_preset_combo_->addItem("1080p", 1080);
    resize_preset_combo_->addItem("720p", 720);
    resize_preset_combo_->addItem("540p", 540);
    resize_preset_combo_->addItem("480p", 480);
    preset_combo_ = new QComboBox(video_group);
    preset_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    preset_combo_->setMinimumContentsLength(18);
    preset_combo_->addItems(QStringList{
        "ultrafast",
        "superfast",
        "veryfast",
        "faster",
        "fast",
        "medium",
        "slow",
        "slower",
        "veryslow"
    });
    crf_spin_box_ = new QSpinBox(video_group);
    crf_spin_box_->setRange(0, 51);
    video_layout->addRow("Codec", video_codec_combo_);
    video_layout->addRow("Resolution", resize_preset_combo_);
    video_layout->addRow("CRF", crf_spin_box_);
    video_layout->addRow("Preset", preset_combo_);

    auto *audio_group = new QGroupBox("Audio", encode_tab_content);
    auto *audio_layout = new QFormLayout(audio_group);
    audio_format_combo_ = new QComboBox(audio_group);
    audio_format_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    audio_format_combo_->setMinimumContentsLength(18);
    audio_format_combo_->addItem("Auto", static_cast<int>(utsure::core::media::AudioOutputMode::auto_select));
    audio_format_combo_->addItem("AAC", static_cast<int>(utsure::core::media::AudioOutputMode::encode_aac));
    audio_format_combo_->addItem(
        "Copy source",
        static_cast<int>(utsure::core::media::AudioOutputMode::copy_source)
    );
    audio_format_combo_->addItem("No audio", static_cast<int>(utsure::core::media::AudioOutputMode::disable));
    audio_quality_combo_ = new QComboBox(audio_group);
    audio_quality_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    audio_quality_combo_->setMinimumContentsLength(18);
    audio_quality_combo_->addItem("128 kbps", 128);
    audio_quality_combo_->addItem("160 kbps", 160);
    audio_quality_combo_->addItem("192 kbps", 192);
    audio_quality_combo_->addItem("256 kbps", 256);
    audio_quality_combo_->addItem("320 kbps", 320);
    audio_track_combo_ = new QComboBox(audio_group);
    audio_track_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    audio_track_combo_->setMinimumContentsLength(18);
    audio_layout->addRow("Format", audio_format_combo_);
    audio_layout->addRow("Quality", audio_quality_combo_);
    audio_layout->addRow("Track", audio_track_combo_);

    encode_settings_row->addWidget(video_group, 1);
    encode_settings_row->addWidget(audio_group, 1);
    encode_tab_layout->addLayout(encode_settings_row);
    encode_tab_layout->addStretch(1);
    auto *encode_page_layout = new QVBoxLayout(encode_tab_page_);
    encode_page_layout->setContentsMargins(0, 0, 0, 0);
    encode_page_layout->addWidget(wrap_in_scroll_area(encode_tab_content, encode_tab_page_));

    const auto bind_editor_change = [this]() { sync_selected_job_from_editor(); };
    connect(video_codec_combo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [bind_editor_change](int) { bind_editor_change(); });
    connect(preset_combo_, &QComboBox::currentTextChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
    connect(crf_spin_box_, qOverload<int>(&QSpinBox::valueChanged), this, [bind_editor_change](int) { bind_editor_change(); });
    connect(resize_preset_combo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [bind_editor_change](int) { bind_editor_change(); });
    connect(audio_format_combo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this, bind_editor_change](int) {
        bind_editor_change();
        refresh_editor_state();
    });
    connect(audio_quality_combo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [bind_editor_change](int) { bind_editor_change(); });
    connect(audio_track_combo_, qOverload<int>(&QComboBox::activated), this, [this](int) {
        if (is_valid_job_index(selected_job_index_)) {
            jobs_[static_cast<std::size_t>(selected_job_index_)].audio_track_manual_override = true;
        }
    });
    connect(audio_track_combo_, &QComboBox::currentTextChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });

}

void MainWindow::build_special_tab() {
    auto *special_tab_content = new QWidget();
    auto *special_tab_layout = new QVBoxLayout(special_tab_content);
    special_tab_layout->setContentsMargins(8, 8, 8, 8);
    special_tab_layout->setSpacing(8);

    auto *thumbnail_group = new QGroupBox("Thumbnail Pre-roll", special_tab_content);
    auto *thumbnail_layout = new QGridLayout(thumbnail_group);
    thumbnail_enable_check_ = new QCheckBox("Enable thumbnail pre-roll", thumbnail_group);
    const auto thumbnail_row = create_path_field(
        thumbnail_group,
        "Auto thumbnail.* from subtitle folder or manual image",
        "Choose thumbnail image"
    );
    thumbnail_image_path_edit_ = thumbnail_row.line_edit;
    thumbnail_image_browse_button_ = thumbnail_row.browse_button;
    thumbnail_title_edit_ = new QLineEdit(thumbnail_group);
    thumbnail_title_edit_->setPlaceholderText("thumbnail.ass Dialogue actor/name utsure_data text");
    thumbnail_title_edit_->installEventFilter(this);
    thumbnail_auto_button_ = new QPushButton("Auto", thumbnail_group);
    thumbnail_auto_button_->setToolTip("Load thumbnail.* and matching thumbnail.ass from the selected subtitle folder");
    thumbnail_auto_button_->setCursor(Qt::PointingHandCursor);
    thumbnail_reset_title_button_ = new QPushButton("Reset title", thumbnail_group);
    thumbnail_reset_title_button_->setToolTip("Reload the utsure_data text from thumbnail.ass");
    thumbnail_reset_title_button_->setCursor(Qt::PointingHandCursor);
    thumbnail_layout->addWidget(thumbnail_enable_check_, 0, 0, 1, 2);
    thumbnail_layout->addWidget(new QLabel("Picture", thumbnail_group), 1, 0);
    thumbnail_layout->addWidget(thumbnail_row.container, 1, 1);
    thumbnail_layout->addWidget(new QLabel("Title", thumbnail_group), 2, 0);
    thumbnail_layout->addWidget(thumbnail_title_edit_, 2, 1);
    thumbnail_layout->addWidget(thumbnail_auto_button_, 3, 0);
    thumbnail_layout->addWidget(thumbnail_reset_title_button_, 3, 1);
    auto *thumbnail_note = new QLabel(
        "When enabled, the rendered thumbnail is inserted as the first two output frames before intro, main, and endcard content.",
        thumbnail_group
    );
    thumbnail_note->setObjectName("MutedNote");
    thumbnail_note->setWordWrap(true);
    thumbnail_layout->addWidget(thumbnail_note, 4, 0, 1, 2);
    special_tab_layout->addWidget(thumbnail_group);
    special_tab_layout->addStretch(1);
    auto *special_page_layout = new QVBoxLayout(special_tab_page_);
    special_page_layout->setContentsMargins(0, 0, 0, 0);
    special_page_layout->addWidget(wrap_in_scroll_area(special_tab_content, special_tab_page_));

    connect(thumbnail_image_browse_button_, &QPushButton::clicked, this, &MainWindow::choose_thumbnail_image);
    connect(thumbnail_auto_button_, &QPushButton::clicked, this, &MainWindow::restore_selected_job_auto_thumbnail_selection);
    connect(thumbnail_reset_title_button_, &QPushButton::clicked, this, &MainWindow::reset_selected_job_thumbnail_title);

    const auto bind_editor_change = [this]() { sync_selected_job_from_editor(); };
    connect(thumbnail_enable_check_, &QCheckBox::clicked, this, [this](bool) {
        if (!is_valid_job_index(selected_job_index_)) {
            return;
        }

        jobs_[static_cast<std::size_t>(selected_job_index_)].thumbnail_image_manual_override = false;
    });
    connect(thumbnail_enable_check_, &QCheckBox::toggled, this, [bind_editor_change](bool) { bind_editor_change(); });
    connect(thumbnail_image_path_edit_, &QLineEdit::textEdited, this, [this](const QString &) {
        if (!is_valid_job_index(selected_job_index_)) {
            return;
        }

        jobs_[static_cast<std::size_t>(selected_job_index_)].thumbnail_image_manual_override = true;
    });
    connect(thumbnail_title_edit_, &QLineEdit::textEdited, this, [this](const QString &) {
        if (!is_valid_job_index(selected_job_index_)) {
            return;
        }

        jobs_[static_cast<std::size_t>(selected_job_index_)].thumbnail_title_manual_override = true;
    });
    connect(thumbnail_image_path_edit_, &QLineEdit::textChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
    connect(thumbnail_title_edit_, &QLineEdit::textChanged, this, [bind_editor_change](const QString &) { bind_editor_change(); });
}

MainWindow::~MainWindow() {
    delete forced_queue_notification_;
    forced_queue_notification_ = nullptr;
}

QString MainWindow::window_structure_summary() const {
    return QString(
        "Main window structure:\n"
        "- Toolbar: left controls, centered branding, right-side Parallel/priority/start/stop\n"
        "- Queue row: batch queue table plus selected-job details summary\n"
        "- Output strip: output path, auto-name action, and Same as input toggle\n"
        "- Left tabs: Main, Encode, Special, and global Logs, with automatic subtitle selection under Main and custom output naming under Encode\n"
        "- Encode tab: compact Profiles and Resolution row above side-by-side Video and Audio groups\n"
        "- Encode tab Video group: Codec, CRF, and encoder speed Preset; Audio group: Format, Quality, and Track\n"
        "- Right tabs: transport-controlled Preview with trim timeline plus selected-task log"
    );
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event) {
    if (event == nullptr) {
        return;
    }

    const bool accepted = can_accept_source_drop(event->mimeData());
    set_source_drop_overlay_visible(accepted);
    if (accepted) {
        event->acceptProposedAction();
        return;
    }

    event->ignore();
}

void MainWindow::dragMoveEvent(QDragMoveEvent *event) {
    if (event == nullptr) {
        return;
    }

    const bool accepted = can_accept_source_drop(event->mimeData());
    set_source_drop_overlay_visible(accepted);
    if (accepted) {
        event->acceptProposedAction();
        return;
    }

    event->ignore();
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event) {
    set_source_drop_overlay_visible(false);
    if (event != nullptr) {
        event->accept();
    }
}

void MainWindow::dropEvent(QDropEvent *event) {
    set_source_drop_overlay_visible(false);
    if (event == nullptr) {
        return;
    }

    if (!can_accept_source_drop(event->mimeData())) {
        event->ignore();
        return;
    }

    event->acceptProposedAction();
    QStringList dropped_paths{};
    const QList<QUrl> urls = event->mimeData()->urls();
    dropped_paths.reserve(static_cast<qsizetype>(urls.size()));
    for (const QUrl &url : urls) {
        if (url.isLocalFile()) {
            dropped_paths.push_back(QDir::cleanPath(url.toLocalFile().trimmed()));
        }
    }
    if (!dropped_paths.isEmpty()) {
        add_source_jobs_from_paths(dropped_paths);
    }
}

void MainWindow::closeEvent(QCloseEvent *event) {
    shutting_down_ = true;
    if (forced_queue_notification_ != nullptr) {
        delete forced_queue_notification_;
        forced_queue_notification_ = nullptr;
    }
    persist_intro_outro_settings_from_editor();
    QMainWindow::closeEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    update_source_drop_overlay_geometry();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    if (watched == thumbnail_title_edit_ && event != nullptr && event->type() == QEvent::KeyPress) {
        auto *key_event = static_cast<QKeyEvent *>(event);
        const auto modifiers = key_event->modifiers();
        const auto navigation_modifiers =
            modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
        if (key_event->key() == Qt::Key_Down && navigation_modifiers == Qt::NoModifier) {
            thumbnail_title_edit_->end(modifiers.testFlag(Qt::ShiftModifier));
            return true;
        }
    }

    if (watched == preview_time_badge_ && event != nullptr) {
        switch (event->type()) {
        case QEvent::MouseButtonDblClick:
        case QEvent::ContextMenu:
            show_preview_jump_dialog();
            return true;
        default:
            break;
        }
    }

    if ((watched == preview_surface_widget_ || watched == preview_controls_panel_) && event != nullptr) {
        switch (event->type()) {
        case QEvent::Enter:
        case QEvent::MouseMove:
        case QEvent::Show:
        case QEvent::Resize:
            layout_preview_controls_overlay();
            refresh_preview_footer_visibility();
            break;
        case QEvent::Leave:
        case QEvent::Hide:
            QTimer::singleShot(0, this, [this]() { refresh_preview_footer_visibility(); });
            break;
        default:
            break;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

std::optional<utsure::core::job::EncodeJob> MainWindow::build_job_from_entry(
    const int job_index,
    QString &error_message
) const {
    if (job_index < 0 || job_index >= static_cast<int>(jobs_.size())) {
        error_message = "Select a job before building an encode request.";
        return std::nullopt;
    }

    const auto &entry = jobs_[static_cast<std::size_t>(job_index)];
    if (entry.source_path.trimmed().isEmpty()) {
        error_message = "The selected queue row does not have a source video.";
        return std::nullopt;
    }

    if (entry.output_path.trimmed().isEmpty()) {
        error_message = "Set an output path before queuing this job.";
        return std::nullopt;
    }

    if (entry.video_preset.trimmed().isEmpty()) {
        error_message = "The selected video preset is empty.";
        return std::nullopt;
    }

    if (entry.thumbnail_enabled && (!entry.subtitle_enabled || entry.subtitle_path.trimmed().isEmpty())) {
        error_message = "Thumbnail pre-roll needs a selected subtitle so thumbnail.* and thumbnail.ass can be resolved from that folder.";
        return std::nullopt;
    }

    utsure::core::job::EncodeJob job{};
    job.input.main_source_path = qstring_to_path(entry.source_path);
    job.input.selected_main_audio_stream_index = entry.selected_audio_stream_index;
    job.output.output_path = qstring_to_path(entry.output_path);
    job.output.video.codec = entry.video_codec;
    job.output.video.preset = entry.video_preset.trimmed().toUtf8().toStdString();
    job.output.video.crf = entry.video_crf;
    job.output.audio.mode = entry.audio_mode;
    job.output.audio.codec = utsure::core::media::OutputAudioCodec::aac;
    job.output.audio.bitrate_kbps = entry.audio_bitrate_kbps;
    job.output.resize = entry.resize;
    job.output.append_crc32_suffix = app_settings_.output_naming.crc32_suffix_enabled;
    job.execution.threading.cpu_usage_mode = utsure::core::media::CpuUsageMode::auto_select;
    job.execution.process_priority = current_worker_priority();

    if (entry.subtitle_enabled && !entry.subtitle_path.trimmed().isEmpty()) {
        job.subtitles = utsure::core::job::EncodeJobSubtitleSettings{
            .subtitle_path = qstring_to_path(entry.subtitle_path),
            .format_hint = subtitle_format_hint_for_path(entry.subtitle_path).toUtf8().toStdString()
        };
    }

    if (entry.intro_enabled && !entry.intro_path.trimmed().isEmpty()) {
        job.input.intro_source_path = qstring_to_path(entry.intro_path);
    }

    const qint64 bounded_duration_us = std::max<qint64>(entry.duration_us, 0);
    const qint64 trim_in_us = std::clamp<qint64>(entry.trim_in_us, 0, bounded_duration_us);
    const qint64 trim_out_us = std::clamp<qint64>(
        std::max(entry.trim_out_us, trim_in_us),
        trim_in_us,
        bounded_duration_us
    );
    if (trim_in_us > 0) {
        job.input.main_source_trim_in_us = trim_in_us;
    }
    if (bounded_duration_us > 0 && trim_out_us < bounded_duration_us) {
        job.input.main_source_trim_out_us = trim_out_us;
    }

    if (entry.endcard_enabled && !entry.endcard_path.trimmed().isEmpty()) {
        job.input.outro_source_path = qstring_to_path(entry.endcard_path);
    }

    if (entry.thumbnail_enabled) {
        job.thumbnail_preroll = utsure::core::job::EncodeJobThumbnailPrerollSettings{
            .enabled = true,
            .auto_select = !entry.thumbnail_image_manual_override,
            .image_path = (!entry.thumbnail_image_manual_override || entry.thumbnail_image_path.trimmed().isEmpty())
                ? std::optional<std::filesystem::path>{}
                : std::optional<std::filesystem::path>(qstring_to_path(entry.thumbnail_image_path)),
            .overlay_ass_path = std::nullopt,
            .title_text_override = entry.thumbnail_title_manual_override,
            .title_text = entry.thumbnail_title.trimmed().toUtf8().toStdString()
        };
    }

    // Intro/endcard music remains UI-only because encoder-core does not expose separate
    // per-segment music replacement contracts yet.
    return job;
}

utsure::core::job::OutputNamingRequest MainWindow::build_output_naming_request(const UiEncodeJob &job) const {
    const auto source_path = qstring_to_path(job.source_path);
    const auto current_output_path = qstring_to_path(job.output_path);

    std::filesystem::path output_directory{};
    if (job.same_as_input && !source_path.parent_path().empty()) {
        output_directory = source_path.parent_path();
    } else if (!current_output_path.parent_path().empty()) {
        output_directory = current_output_path.parent_path();
    } else if (!source_path.parent_path().empty()) {
        output_directory = source_path.parent_path();
    }

    const std::string extension_hint = current_output_path.has_extension()
        ? current_output_path.extension().string()
        : std::string{};
    const bool source_audio_known = job.inspected_source_info.has_value();
    const std::optional<utsure::core::media::AudioStreamInfo> source_audio_stream =
        source_audio_known ? job.inspected_source_info->primary_audio_stream : std::nullopt;
    std::optional<int> output_width{};
    std::optional<int> output_height{};
    if (job.inspected_source_info.has_value() && job.inspected_source_info->primary_video_stream.has_value()) {
        output_width = job.inspected_source_info->primary_video_stream->width;
        output_height = job.inspected_source_info->primary_video_stream->height;
        const auto resize_result = utsure::core::job::calculate_resize_dimensions(
            utsure::core::job::ResizeSourceDimensions{
                .width = *output_width,
                .height = *output_height,
                .sample_aspect_ratio = job.inspected_source_info->primary_video_stream->sample_aspect_ratio
            },
            job.resize
        );
        if (resize_result.succeeded()) {
            output_width = resize_result.dimensions->width;
            output_height = resize_result.dimensions->height;
        }
    }

    return utsure::core::job::OutputNamingRequest{
        .source_path = source_path,
        .output_directory = output_directory,
        .custom_text = job.output_name_custom_text.trimmed().toUtf8().toStdString(),
        .extension_hint = extension_hint,
        .video_codec = job.video_codec,
        .audio_settings = {
            .mode = job.audio_mode,
            .codec = utsure::core::media::OutputAudioCodec::aac,
            .bitrate_kbps = job.audio_bitrate_kbps
        },
        .source_audio_known = source_audio_known,
        .source_audio_stream = source_audio_stream,
        .output_width = output_width,
        .output_height = output_height
    };
}

utsure::core::job::EncodeJobProcessPriority MainWindow::current_worker_priority() const {
    switch (static_cast<utsure::core::job::EncodeJobProcessPriority>(priority_combo_->currentData().toInt())) {
    case utsure::core::job::EncodeJobProcessPriority::high:
        return utsure::core::job::EncodeJobProcessPriority::high;
    case utsure::core::job::EncodeJobProcessPriority::above_normal:
        return utsure::core::job::EncodeJobProcessPriority::above_normal;
    case utsure::core::job::EncodeJobProcessPriority::normal:
        return utsure::core::job::EncodeJobProcessPriority::normal;
    case utsure::core::job::EncodeJobProcessPriority::below_normal:
        return utsure::core::job::EncodeJobProcessPriority::below_normal;
    case utsure::core::job::EncodeJobProcessPriority::low:
    default:
        return utsure::core::job::EncodeJobProcessPriority::low;
    }
}

void MainWindow::handle_worker_priority_changed(const int /*index*/) {
    const auto priority = current_worker_priority();
    int updated_runner_count = 0;
    for (const auto &slot : runner_slots_) {
        if (slot.controller == nullptr || !slot.controller->is_running()) {
            continue;
        }

        slot.controller->set_process_priority(priority);
        ++updated_runner_count;
    }

    if (updated_runner_count > 0) {
        append_session_log(
            QString("[info] Updated priority to %1 for %2 active encode worker(s); newly dispatched jobs will use it too.")
                .arg(QString::fromUtf8(utsure::core::job::to_display_string(priority)))
                .arg(updated_runner_count)
        );
    }
}

QString MainWindow::selected_job_name() const {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return "No job selected";
    }

    return queue_source_display_name(jobs_[static_cast<std::size_t>(selected_job_index_)]);
}

QString MainWindow::format_job_state_text(const UiEncodeJob &job) const {
    switch (job.state) {
    case UiJobState::starting:
        return "Starting";
    case UiJobState::running:
        return format_progress_percentage(job.encode_progress_fraction.value_or(0.0));
    case UiJobState::cancel_requested:
        return "Canceling";
    case UiJobState::finishing:
        return "Finishing";
    case UiJobState::completed:
        return "Finished";
    case UiJobState::failed:
        return "Failed";
    case UiJobState::canceled:
        return "Canceled";
    case UiJobState::queued:
    default:
        return job_has_minimum_required_fields(job) ? "Ready" : QString();
    }
}

QString MainWindow::format_job_state_display_text(const UiEncodeJob &job) const {
    return display_text_or_fallback(format_job_state_text(job), "Not ready");
}

bool MainWindow::job_is_terminal(const UiEncodeJob &job) const {
    return job.state == UiJobState::completed ||
        job.state == UiJobState::failed ||
        job.state == UiJobState::canceled;
}

bool MainWindow::any_runner_slot_running() const {
    return std::any_of(
        runner_slots_.begin(),
        runner_slots_.end(),
        [](const RunnerSlot &slot) {
            return slot.controller != nullptr && slot.controller->is_running();
        }
    );
}

int MainWindow::active_runner_count() const {
    return static_cast<int>(std::count_if(
        runner_slots_.begin(),
        runner_slots_.end(),
        [](const RunnerSlot &slot) {
            return slot.controller != nullptr && slot.controller->is_running();
        }
    ));
}

int MainWindow::configured_parallel_job_count() const {
    return std::max(parallel_batch_summary_.selected_job_count, 1);
}

int MainWindow::find_free_runner_slot_index() const {
    for (int index = 0; index < static_cast<int>(runner_slots_.size()); ++index) {
        const auto &slot = runner_slots_[static_cast<std::size_t>(index)];
        if (slot.controller != nullptr && !slot.controller->is_running() && slot.active_job_index < 0) {
            return index;
        }
    }

    return -1;
}

std::vector<int> MainWindow::selected_queue_job_indices() const {
    std::vector<int> rows{};
    if (queue_table_ == nullptr) {
        if (is_valid_job_index(selected_job_index_)) {
            rows.push_back(selected_job_index_);
        }
        return rows;
    }

    const auto ranges = queue_table_->selectedRanges();
    for (const auto &range : ranges) {
        for (int row = range.topRow(); row <= range.bottomRow(); ++row) {
            if (is_valid_job_index(row)) {
                rows.push_back(row);
            }
        }
    }
    std::sort(rows.begin(), rows.end());
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
    if (rows.empty() && is_valid_job_index(selected_job_index_)) {
        rows.push_back(selected_job_index_);
    }
    return rows;
}

double MainWindow::current_busy_spinner_progress_fraction() const {
    double total_fraction = 0.0;
    int active_count = 0;

    // The toolbar busy button represents the whole active queue, so parallel runs
    // use the mean of the currently running job fractions.
    for (const auto &slot : runner_slots_) {
        if (slot.controller == nullptr || !slot.controller->is_running()) {
            continue;
        }

        if (!is_valid_job_index(slot.active_job_index)) {
            continue;
        }

        const auto &job = jobs_[static_cast<std::size_t>(slot.active_job_index)];
        if (job.state != UiJobState::running &&
            job.state != UiJobState::starting &&
            job.state != UiJobState::cancel_requested &&
            job.state != UiJobState::finishing) {
            continue;
        }

        total_fraction += clamp_progress_fraction(job.encode_progress_fraction.value_or(0.0));
        ++active_count;
    }

    if (active_count <= 0) {
        return 0.0;
    }

    return clamp_progress_fraction(total_fraction / static_cast<double>(active_count));
}

std::optional<double> MainWindow::current_taskbar_progress_fraction() const {
    const auto active_fraction_for_slot = [this](const RunnerSlot &slot) -> std::optional<double> {
        if (slot.controller == nullptr || !slot.controller->is_running() || !is_valid_job_index(slot.active_job_index)) {
            return std::nullopt;
        }

        const auto &job = jobs_[static_cast<std::size_t>(slot.active_job_index)];
        if (job.state != UiJobState::starting &&
            job.state != UiJobState::running &&
            job.state != UiJobState::cancel_requested &&
            job.state != UiJobState::finishing) {
            return std::nullopt;
        }

        return clamp_progress_fraction(job.encode_progress_fraction.value_or(0.0));
    };

    // Windows exposes one taskbar progress indicator per window. Prefer an
    // actively encoding selected job, then use the first runner slot so
    // parallel runs remain stable instead of averaging unrelated videos.
    for (const auto &slot : runner_slots_) {
        if (slot.active_job_index == selected_job_index_) {
            if (const auto fraction = active_fraction_for_slot(slot); fraction.has_value()) {
                return fraction;
            }
        }
    }

    for (const auto &slot : runner_slots_) {
        if (const auto fraction = active_fraction_for_slot(slot); fraction.has_value()) {
            return fraction;
        }
    }

    return std::nullopt;
}

QString MainWindow::format_parallel_tooltip() const {
    return QString("Parallel: %1\nJobs: %2\nThreads/job: %3\nBuffer/job: %4")
        .arg(parallel_batch_summary_.enabled ? "On" : "Off")
        .arg(parallel_batch_summary_.selected_job_count)
        .arg(parallel_batch_summary_.threads_per_job)
        .arg(parallel_batch_summary_.video_frame_queue_depth);
}

QString MainWindow::normalized_output_path_key(const QString &path_text) const {
    const auto path = qstring_to_path(path_text.trimmed());
    if (path.empty()) {
        return {};
    }

    std::error_code error{};
    auto absolute_path = std::filesystem::absolute(path, error);
    if (error) {
        absolute_path = path;
    }

#ifdef _WIN32
    return QString::fromStdWString(absolute_path.lexically_normal().generic_wstring()).toLower();
#else
    return QString::fromStdString(absolute_path.lexically_normal().generic_string());
#endif
}

bool MainWindow::job_has_minimum_required_fields(const UiEncodeJob &job) const {
    return !job.source_path.trimmed().isEmpty() &&
        !job.output_path.trimmed().isEmpty() &&
        !job.video_preset.trimmed().isEmpty();
}

bool MainWindow::is_valid_job_index(const int index) const {
    return index >= 0 && index < static_cast<int>(jobs_.size());
}

bool MainWindow::can_accept_source_drop(const QMimeData *mime_data) const {
    if (queue_run_active_ || queue_start_planning_active_ || import_in_progress_ ||
        mime_data == nullptr || !mime_data->hasUrls()) {
        return false;
    }

    const QList<QUrl> urls = mime_data->urls();
    for (const QUrl &url : urls) {
        if (!url.isLocalFile()) {
            continue;
        }

        const QString local_path = QDir::cleanPath(url.toLocalFile().trimmed());
        if (local_path.isEmpty()) {
            continue;
        }

        QFileInfo info(local_path);
        if (info.isDir() || BatchImportPlanner::is_supported_video_path(qstring_to_path(local_path))) {
            return true;
        }
        if (utsure::core::media::SourceImportPaths::is_supported_drop_candidate(qstring_to_path(local_path))) {
            return true;
        }
    }

    return false;
}

qint64 MainWindow::selected_job_frame_step_us() const {
    if (!is_valid_job_index(selected_job_index_)) {
        return 41708;
    }

    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const double frame_rate = job.inspected_source_info.has_value() &&
            job.inspected_source_info->primary_video_stream.has_value()
        ? rational_to_double(job.inspected_source_info->primary_video_stream->average_frame_rate)
        : 0.0;
    return frame_rate > 0.0
        ? static_cast<qint64>(std::llround(1000000.0 / frame_rate))
        : 41708;
}

void MainWindow::add_source_jobs() {
    const QStringList selected_paths = QFileDialog::getOpenFileNames(
        this,
        "Add Source Jobs",
        QString(),
        video_file_filter()
    );
    if (!selected_paths.isEmpty()) {
        add_source_jobs_from_paths(selected_paths);
    }
}

struct MainWindow::PreparedImport {
    BatchImportPlan plan;
    std::vector<std::optional<utsure::core::subtitles::SubtitleAutoSelectionResult>> subtitle_selections;
    utsure::core::media::MediaInspectionResult inspection;
    QString error;
};

void MainWindow::add_source_jobs_from_paths(const QStringList &paths) {
    if (shutting_down_ || queue_run_active_ || queue_start_planning_active_ || import_in_progress_ || paths.isEmpty()) {
        return;
    }

    utsure::app::startup::begin_import();
    std::vector<std::filesystem::path> import_paths{};
    import_paths.reserve(static_cast<std::size_t>(paths.size()));
    for (const QString &path : paths) {
        if (!path.trimmed().isEmpty()) {
            import_paths.push_back(qstring_to_path(path.trimmed()));
        }
    }
    auto promise = std::make_shared<QPromise<PreparedImport>>();
    auto *watcher = new QFutureWatcher<PreparedImport>(this);
    connect(watcher, &QFutureWatcher<PreparedImport>::finished, this, [this, watcher] {
        watcher->deleteLater();
        import_in_progress_ = false;
        if (shutting_down_) {
            return;
        }
        auto result = watcher->future().takeResult();
        if (!result.error.isEmpty()) {
            append_session_log(result.error);
            utsure::app::startup::finish_import(0);
            refresh_toolbar_state();
            return;
        }
        append_imported_jobs(std::move(result));
    });
    import_in_progress_ = true;
    refresh_toolbar_state();
    promise->start();
    watcher->setFuture(promise->future());
    QThreadPool::globalInstance()->start(QRunnable::create([promise, paths = std::move(import_paths)] {
        PreparedImport result;
        try {
            result.plan = BatchImportPlanner::plan(paths);
            if (!result.plan.jobs.empty()) {
                result.inspection = utsure::core::media::MediaInspector::inspect(result.plan.jobs.front().source_path);
            }
            result.subtitle_selections.resize(result.plan.jobs.size());
            for (std::size_t index = 0; index < result.plan.jobs.size(); ++index) {
                const auto &job = result.plan.jobs[index];
                if (index == 0 || !job.subtitle_path.has_value()) {
                    result.subtitle_selections[index] =
                        utsure::core::subtitles::SubtitleAutoSelector::select(job.source_path);
                }
            }
        } catch (const std::exception &error) {
            result.error = QString("[error] Source import failed: %1").arg(QString::fromUtf8(error.what()));
        }
        promise->addResult(std::move(result));
        promise->finish();
    }), 1);
}

void MainWindow::append_imported_jobs(PreparedImport result) {
    const auto &import_plan = result.plan;
    if (import_plan.jobs.empty()) {
        utsure::app::startup::finish_import(0);
        append_session_log("[warning] No supported video files were found in the import selection.");
        refresh_toolbar_state();
        return;
    }

    const int first_new_index = static_cast<int>(jobs_.size());
    for (std::size_t index = 0; index < import_plan.jobs.size(); ++index) {
        const auto &planned_job = import_plan.jobs[index];
        const QString path = path_to_qstring(planned_job.source_path);
        QFileInfo info(path);
        UiEncodeJob job{};
        apply_last_used_settings_to_job(job);
        job.source_path = QDir::toNativeSeparators(path);
        job.source_name = info.fileName();
        job.type_label = info.suffix().isEmpty() ? "-" : "." + info.suffix().toLower();
        job.input_size_bytes = info.exists() ? info.size() : -1;
        job.original_import_index = first_new_index + planned_job.original_import_index;
        job.detected_season_number = planned_job.order.season_number;
        job.detected_episode_number = planned_job.order.episode_number;
        job.detected_version_number = planned_job.order.version_number;
        job.queue_order_index = static_cast<int>(jobs_.size());
        const auto &selection = result.subtitle_selections[index];
        if (selection.has_value() && selection->has_selection()) {
            job.subtitle_enabled = true;
            job.subtitle_path = path_to_qstring(selection->selected_candidate->subtitle_path);
        } else if (!selection.has_value() && planned_job.subtitle_path.has_value()) {
            job.subtitle_enabled = true;
            job.subtitle_path = path_to_qstring(*planned_job.subtitle_path);
            job.subtitle_manual_override = false;
        }
        if (!planned_job.warning.empty()) {
            job.last_status_message = QString::fromStdString(planned_job.warning);
        }
        jobs_.push_back(std::move(job));
        jobs_.back().last_status_message = job_has_minimum_required_fields(jobs_.back())
            ? (jobs_.back().last_status_message.trimmed().isEmpty() ? "Ready to queue." : jobs_.back().last_status_message)
            : "Select an output path to make the job runnable.";
        append_session_log(QString("[info] Added '%1' to the queue.").arg(info.fileName()));
        if (!planned_job.warning.empty()) {
            append_session_log(QString("[warning] %1: %2").arg(info.fileName(), QString::fromStdString(planned_job.warning)));
        }
        if (!planned_job.subtitle_path.has_value() && selection.has_value() && !selection->decision_summary.empty()) {
            append_session_log("[info] " + to_qstring(selection->decision_summary));
        }
    }

    refresh_queue_order_indices();
    for (auto &job : jobs_) {
        job.queue_order_manual = false;
    }
    recompute_automatic_output_paths_for_queue();
    select_job(first_new_index, &result.inspection);
    utsure::app::startup::finish_import(static_cast<int>(import_plan.jobs.size()));
}

void MainWindow::remove_selected_job() {
    if (queue_run_active_ || queue_start_planning_active_) {
        return;
    }

    auto rows = selected_queue_job_indices();
    if (rows.empty()) {
        return;
    }

    for (auto iterator = rows.rbegin(); iterator != rows.rend(); ++iterator) {
        if (!is_valid_job_index(*iterator)) {
            continue;
        }
        append_session_log(QString("[info] Removed '%1' from the queue.")
            .arg(queue_source_display_name(jobs_[static_cast<std::size_t>(*iterator)])));
        jobs_.erase(jobs_.begin() + *iterator);
    }

    if (jobs_.empty()) {
        selected_job_index_ = -1;
    } else if (rows.front() >= static_cast<int>(jobs_.size())) {
        selected_job_index_ = static_cast<int>(jobs_.size()) - 1;
    } else {
        selected_job_index_ = rows.front();
    }

    refresh_queue_order_indices();
    recompute_automatic_output_paths_for_queue();
    if (selected_job_index_ >= 0) {
        select_job(selected_job_index_);
    } else {
        refresh_all_views();
    }
}

void MainWindow::move_selected_jobs(const int direction) {
    if (queue_run_active_ || queue_start_planning_active_ || direction == 0) {
        return;
    }

    auto rows = selected_queue_job_indices();
    if (rows.empty()) {
        return;
    }

    const bool moving_up = direction < 0;
    if ((moving_up && rows.front() <= 0) ||
        (!moving_up && rows.back() >= static_cast<int>(jobs_.size()) - 1)) {
        return;
    }

    if (moving_up) {
        for (const int row : rows) {
            std::swap(jobs_[static_cast<std::size_t>(row)], jobs_[static_cast<std::size_t>(row - 1)]);
        }
        for (int &row : rows) {
            --row;
        }
    } else {
        for (auto iterator = rows.rbegin(); iterator != rows.rend(); ++iterator) {
            const int row = *iterator;
            std::swap(jobs_[static_cast<std::size_t>(row)], jobs_[static_cast<std::size_t>(row + 1)]);
        }
        for (int &row : rows) {
            ++row;
        }
    }

    refresh_queue_order_indices();
    for (auto &job : jobs_) {
        job.queue_order_manual = true;
    }
    recompute_automatic_output_paths_for_queue();
    selected_job_index_ = rows.front();
    refresh_all_views();
    if (queue_table_ != nullptr) {
        const QSignalBlocker blocker(queue_table_);
        queue_table_->clearSelection();
        auto *selection_model = queue_table_->selectionModel();
        for (const int row : rows) {
            if (row >= 0 && row < queue_table_->rowCount()) {
                if (selection_model != nullptr) {
                    selection_model->select(
                        queue_table_->model()->index(row, 0),
                        QItemSelectionModel::Select | QItemSelectionModel::Rows
                    );
                }
            }
        }
        queue_table_->setCurrentCell(selected_job_index_, 0);
    }
}

void MainWindow::sort_queue_by_detected_order() {
    if (queue_run_active_ || queue_start_planning_active_) {
        return;
    }

    std::stable_sort(jobs_.begin(), jobs_.end(), [](const UiEncodeJob &left, const UiEncodeJob &right) {
        if (left.detected_season_number != right.detected_season_number) {
            if (!left.detected_season_number.has_value()) {
                return false;
            }
            if (!right.detected_season_number.has_value()) {
                return true;
            }
            return *left.detected_season_number < *right.detected_season_number;
        }
        if (left.detected_episode_number != right.detected_episode_number) {
            if (!left.detected_episode_number.has_value()) {
                return false;
            }
            if (!right.detected_episode_number.has_value()) {
                return true;
            }
            return *left.detected_episode_number < *right.detected_episode_number;
        }
        const int natural = BatchImportPlanner::natural_compare(
            left.source_name.toStdString(),
            right.source_name.toStdString()
        );
        if (natural != 0) {
            return natural < 0;
        }
        return left.original_import_index < right.original_import_index;
    });
    refresh_queue_order_indices();
    for (auto &job : jobs_) {
        job.queue_order_manual = false;
    }
    recompute_automatic_output_paths_for_queue();
    select_job(jobs_.empty() ? -1 : 0);
}

void MainWindow::sort_queue_naturally() {
    if (queue_run_active_ || queue_start_planning_active_) {
        return;
    }

    std::stable_sort(jobs_.begin(), jobs_.end(), [](const UiEncodeJob &left, const UiEncodeJob &right) {
        const int natural = BatchImportPlanner::natural_compare(
            left.source_name.toStdString(),
            right.source_name.toStdString()
        );
        if (natural != 0) {
            return natural < 0;
        }
        return left.original_import_index < right.original_import_index;
    });
    refresh_queue_order_indices();
    for (auto &job : jobs_) {
        job.queue_order_manual = false;
    }
    recompute_automatic_output_paths_for_queue();
    select_job(jobs_.empty() ? -1 : 0);
}

void MainWindow::show_queue_context_menu(const QPoint &position) {
    if (queue_table_ == nullptr || queue_run_active_ || queue_start_planning_active_) {
        return;
    }

    int row = queue_table_->indexAt(position).row();
    if (!is_valid_job_index(row)) {
        row = selected_job_index_;
    }
    if (!is_valid_job_index(row)) {
        return;
    }

    const auto selected_rows = selected_queue_job_indices();
    const bool clicked_selected_row = std::find(selected_rows.begin(), selected_rows.end(), row) != selected_rows.end();
    if (!clicked_selected_row && row != selected_job_index_) {
        select_job(row);
    }

    QMenu menu(this);
    QAction *move_up_action = menu.addAction("Move Selected Up");
    QAction *move_down_action = menu.addAction("Move Selected Down");
    menu.addSeparator();
    QAction *sort_detected_action = menu.addAction("Sort by Detected Episode");
    QAction *sort_natural_action = menu.addAction("Natural Sort by Filename");
    menu.addSeparator();
    QAction *duplicate_action = menu.addAction("Duplicate Row");
    QAction *remove_action = menu.addAction("Remove Selected");
    duplicate_action->setEnabled(selected_queue_job_indices().size() <= 1U);
    QAction *selected_action = menu.exec(queue_table_->viewport()->mapToGlobal(position));
    if (selected_action == move_up_action) {
        move_selected_jobs(-1);
    } else if (selected_action == move_down_action) {
        move_selected_jobs(1);
    } else if (selected_action == sort_detected_action) {
        sort_queue_by_detected_order();
    } else if (selected_action == sort_natural_action) {
        sort_queue_naturally();
    } else if (selected_action == duplicate_action) {
        duplicate_job(row);
    } else if (selected_action == remove_action) {
        remove_selected_job();
    }
}

void MainWindow::duplicate_job(const int source_index) {
    if (queue_run_active_ || queue_start_planning_active_ || !is_valid_job_index(source_index)) {
        return;
    }

    if (source_index == selected_job_index_) {
        sync_selected_job_from_editor();
    }
    if (!is_valid_job_index(source_index)) {
        return;
    }

    const UiEncodeJob original_job = jobs_[static_cast<std::size_t>(source_index)];
    const auto automatic_output_request = build_output_naming_request(original_job);
    const std::string duplicate_counter_key =
        utsure::core::job::OutputNaming::sequence_counter_key(automatic_output_request, app_settings_.output_naming);
    const auto duplicate_result = duplicate_encode_entry(DuplicateEncodeEntryRequest{
        .original = DuplicateEncodeEntryState{
            .source_path = original_job.source_path,
            .source_name = original_job.source_name,
            .output_name_custom_text = original_job.output_name_custom_text,
            .output_path = original_job.output_path,
            .output_path_manual_override = original_job.output_path_manual_override,
            .same_as_input = original_job.same_as_input,
            .subtitle_enabled = original_job.subtitle_enabled,
            .subtitle_path = original_job.subtitle_path,
            .subtitle_manual_override = original_job.subtitle_manual_override,
            .video_codec = original_job.video_codec,
            .video_preset = original_job.video_preset,
            .video_crf = original_job.video_crf,
            .audio_mode = original_job.audio_mode,
            .audio_bitrate_kbps = original_job.audio_bitrate_kbps,
            .selected_audio_stream_index = original_job.selected_audio_stream_index,
            .audio_track_manual_override = original_job.audio_track_manual_override
        },
        .automatic_output_request = automatic_output_request,
        .naming_template = app_settings_.output_naming,
        .stored_sequence_number = app_settings_.sequence_counter_value(duplicate_counter_key)
    });

    UiEncodeJob duplicate_entry = original_job;
    reset_job_for_rerun(duplicate_entry);
    const DuplicateEncodeEntryState &duplicate_state = duplicate_result.duplicate;
    duplicate_entry.source_path = duplicate_state.source_path;
    duplicate_entry.source_name = duplicate_state.source_name;
    duplicate_entry.output_name_custom_text = duplicate_state.output_name_custom_text;
    duplicate_entry.output_path = duplicate_state.output_path;
    duplicate_entry.output_path_manual_override = duplicate_state.output_path_manual_override;
    duplicate_entry.output_path_is_auto = !duplicate_state.output_path_manual_override;
    duplicate_entry.same_as_input = duplicate_state.same_as_input;
    duplicate_entry.subtitle_enabled = duplicate_state.subtitle_enabled;
    duplicate_entry.subtitle_path = duplicate_state.subtitle_path;
    duplicate_entry.subtitle_manual_override = duplicate_state.subtitle_manual_override;
    duplicate_entry.video_codec = duplicate_state.video_codec;
    duplicate_entry.video_preset = duplicate_state.video_preset;
    duplicate_entry.video_crf = duplicate_state.video_crf;
    duplicate_entry.audio_mode = duplicate_state.audio_mode;
    duplicate_entry.audio_bitrate_kbps = duplicate_state.audio_bitrate_kbps;
    duplicate_entry.selected_audio_stream_index = duplicate_state.selected_audio_stream_index;
    duplicate_entry.audio_track_manual_override = duplicate_state.audio_track_manual_override;
    duplicate_entry.original_import_index = static_cast<int>(jobs_.size());

    if (!duplicate_result.diagnostic.trimmed().isEmpty()) {
        append_session_log(QString("[warning] %1").arg(duplicate_result.diagnostic.trimmed()));
    }
    if (duplicate_result.output_path_generation_failed) {
        append_session_log(
            QString("[error] Could not duplicate '%1' because no safe output path could be reserved.")
                .arg(queue_source_display_name(original_job))
        );
        return;
    }

    if (duplicate_result.sequence_counter_reserved) {
        app_settings_.set_sequence_counter_value(
            duplicate_result.sequence_counter_key,
            duplicate_result.persisted_sequence_number
        );
    }

    QString save_error;
    if (duplicate_result.sequence_counter_reserved && !app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("save duplicate sequence counter", save_error);
    }

    duplicate_entry.last_status_message = job_has_minimum_required_fields(duplicate_entry)
        ? "Ready to queue."
        : "Select an output path to make the job runnable.";

    const int insert_index = source_index + 1;
    jobs_.insert(jobs_.begin() + insert_index, std::move(duplicate_entry));
    refresh_queue_order_indices();
    recompute_automatic_output_paths_for_queue();
    append_session_log(
        QString("[info] Duplicated '%1' as '%2'.")
            .arg(queue_source_display_name(original_job))
            .arg(queue_source_display_name(jobs_[static_cast<std::size_t>(insert_index)]))
    );
    select_job(insert_index);
}

void MainWindow::show_settings_dialog() {
    if (queue_run_active_ || queue_start_planning_active_) {
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Settings");
    dialog.setModal(true);
    dialog.resize(460, 520);

    auto *layout = new QVBoxLayout(&dialog);
    auto *workflow_group = new QGroupBox("Personal workflow", &dialog);
    auto *workflow_layout = new QVBoxLayout(workflow_group);
    auto *toshi_mode_check = new QCheckBox("Enable Toshi mode", workflow_group);
    toshi_mode_check->setToolTip("Use selected text to help find matching .ass subtitles.");
    toshi_mode_check->setChecked(app_settings_.toshi_mode_enabled);
    workflow_layout->addWidget(toshi_mode_check);
    layout->addWidget(workflow_group);

    auto *font_group = new QGroupBox("UI font", &dialog);
    auto *font_layout = new QFormLayout(font_group);
    auto *font_family_combo = new QComboBox(font_group);
    font_family_combo->addItems(UiFontManager::available_font_families());
    const QString saved_font_family = app_settings_.ui_font.family.trimmed();
    if (!saved_font_family.isEmpty() && font_family_combo->findText(saved_font_family, Qt::MatchFixedString) < 0) {
        font_family_combo->addItem(saved_font_family);
    }
    int saved_font_index = font_family_combo->findText(saved_font_family, Qt::MatchFixedString);
    if (saved_font_index < 0) {
        saved_font_index = font_family_combo->findText("Pyidaungsu", Qt::MatchFixedString);
    }
    if (saved_font_index >= 0) {
        font_family_combo->setCurrentIndex(saved_font_index);
    }
    auto *font_size_spin = new QSpinBox(font_group);
    font_size_spin->setRange(6, 24);
    font_size_spin->setValue(std::clamp(app_settings_.ui_font.point_size, 6, 24));
    auto *reset_font_button = new QPushButton("Reset to Pyidaungsu", font_group);
    reset_font_button->setCursor(Qt::PointingHandCursor);
    font_layout->addRow("Family", font_family_combo);
    font_layout->addRow("Size", font_size_spin);
    font_layout->addRow(QString{}, reset_font_button);
    layout->addWidget(font_group);

    auto *naming_group = new QGroupBox("Output naming", &dialog);
    auto *naming_layout = new QVBoxLayout(naming_group);

    auto *token_list = new QListWidget(naming_group);
    token_list->setSelectionMode(QAbstractItemView::SingleSelection);
    token_list->setDragEnabled(true);
    token_list->setAcceptDrops(true);
    token_list->setDropIndicatorShown(true);
    token_list->setDragDropMode(QAbstractItemView::InternalMove);
    token_list->setDefaultDropAction(Qt::MoveAction);
    token_list->setDragDropOverwriteMode(false);
    token_list->setAlternatingRowColors(true);
    token_list->setToolTip("Drag rows to change output filename token order.");
    naming_layout->addWidget(token_list, 1);

    auto *token_buttons = new QWidget(naming_group);
    auto *token_buttons_layout = new QHBoxLayout(token_buttons);
    token_buttons_layout->setContentsMargins(0, 0, 0, 0);
    token_buttons_layout->setSpacing(6);
    auto *move_up_button = new QPushButton(token_buttons);
    move_up_button->setToolTip("Move selected token up");
    move_up_button->setCursor(Qt::PointingHandCursor);
    apply_icon_or_text(move_up_button, ":/icons/chevron-up.png", "Up", QSize(14, 14), 30, 30, true);
    auto *move_down_button = new QPushButton(token_buttons);
    move_down_button->setToolTip("Move selected token down");
    move_down_button->setCursor(Qt::PointingHandCursor);
    apply_icon_or_text(move_down_button, ":/icons/chevron-down.png", "Down", QSize(14, 14), 30, 30, true);
    auto *reset_button = new QPushButton("Reset", token_buttons);
    reset_button->setCursor(Qt::PointingHandCursor);
    token_buttons_layout->addWidget(move_up_button);
    token_buttons_layout->addWidget(move_down_button);
    token_buttons_layout->addStretch(1);
    token_buttons_layout->addWidget(reset_button);
    naming_layout->addWidget(token_buttons);

    auto *crc32_suffix_check = new QCheckBox("CRC32", naming_group);
    crc32_suffix_check->setToolTip("Append a CRC32 tag after successful encode.");
    crc32_suffix_check->setChecked(app_settings_.output_naming.crc32_suffix_enabled);
    naming_layout->addWidget(crc32_suffix_check);

    layout->addWidget(naming_group, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);

    const auto populate_token_list = [token_list](const utsure::core::job::OutputNamingTemplate &settings) {
        token_list->clear();
        const auto tokens = settings.tokens.empty()
            ? utsure::core::job::OutputNaming::default_template().tokens
            : settings.tokens;
        for (const auto &token : tokens) {
            auto *item = new QListWidgetItem(QStringLiteral("⋮⋮ %1").arg(output_naming_token_label(token.type)));
            item->setData(Qt::UserRole, output_naming_token_type_text(token.type));
            item->setFlags(
                item->flags() |
                Qt::ItemIsUserCheckable |
                Qt::ItemIsEnabled |
                Qt::ItemIsSelectable |
                Qt::ItemIsDragEnabled |
                Qt::ItemIsDropEnabled
            );
            item->setCheckState(token.enabled ? Qt::Checked : Qt::Unchecked);
            token_list->addItem(item);
        }
        if (token_list->count() > 0) {
            token_list->setCurrentRow(0);
        }
    };

    const auto move_current_row = [token_list](const int direction) {
        const int current_row = token_list->currentRow();
        const int target_row = current_row + direction;
        if (current_row < 0 || target_row < 0 || target_row >= token_list->count()) {
            return;
        }

        auto *item = token_list->takeItem(current_row);
        token_list->insertItem(target_row, item);
        token_list->setCurrentRow(target_row);
    };

    const auto read_token_settings = [token_list, this]() {
        auto settings = app_settings_.output_naming;
        settings.tokens.clear();
        for (int row = 0; row < token_list->count(); ++row) {
            const auto *item = token_list->item(row);
            if (item == nullptr) {
                continue;
            }

            const auto token_type = utsure::core::job::OutputNaming::token_type_from_string(
                item->data(Qt::UserRole).toString().toStdString()
            );
            if (!token_type.has_value()) {
                continue;
            }

            settings.tokens.push_back(utsure::core::job::OutputNamingToken{
                .type = *token_type,
                .enabled = item->checkState() == Qt::Checked,
                .sequence_padding = 2
            });
        }
        if (settings.tokens.empty()) {
            settings = utsure::core::job::OutputNaming::default_template();
        }
        return settings;
    };

    connect(move_up_button, &QPushButton::clicked, &dialog, [move_current_row]() { move_current_row(-1); });
    connect(move_down_button, &QPushButton::clicked, &dialog, [move_current_row]() { move_current_row(1); });
    connect(reset_button, &QPushButton::clicked, &dialog, [populate_token_list, crc32_suffix_check]() {
        populate_token_list(utsure::core::job::OutputNaming::default_template());
        crc32_suffix_check->setChecked(utsure::core::job::OutputNaming::default_template().crc32_suffix_enabled);
    });
    connect(reset_font_button, &QPushButton::clicked, &dialog, [font_family_combo, font_size_spin]() {
        const auto defaults = UiFontManager::default_settings();
        int font_index = font_family_combo->findText(defaults.family, Qt::MatchFixedString);
        if (font_index < 0) {
            font_family_combo->addItem(defaults.family);
            font_index = font_family_combo->findText(defaults.family, Qt::MatchFixedString);
        }
        if (font_index >= 0) {
            font_family_combo->setCurrentIndex(font_index);
        }
        font_size_spin->setValue(defaults.point_size);
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    populate_token_list(app_settings_.output_naming);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    app_settings_.output_naming = read_token_settings();
    app_settings_.output_naming.crc32_suffix_enabled = crc32_suffix_check->isChecked();
    app_settings_.toshi_mode_enabled = toshi_mode_check->isChecked();
    app_settings_.ui_font = AppSettings::UiFontSettings{
        .family = font_family_combo->currentText().trimmed(),
        .point_size = font_size_spin->value(),
        .use_bundled_myanmar_fallback = true
    };
    if (auto *application = qobject_cast<QApplication *>(QApplication::instance())) {
        const auto font_resolution = UiFontManager::apply(*application, app_settings_.ui_font);
        if (!font_resolution.diagnostic.trimmed().isEmpty()) {
            append_session_log("[info] " + font_resolution.diagnostic);
        }
    }
    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("save settings", save_error);
    }

    recompute_automatic_output_paths_for_queue();
    for (int index = 0; index < static_cast<int>(jobs_.size()); ++index) {
        if (app_settings_.toshi_mode_enabled) {
            apply_automatic_subtitle_selection(index, false);
        }
    }
    append_session_log("[info] Settings updated.");
    refresh_all_views();
}

void MainWindow::refresh_profile_combo() {
    if (profile_combo_ == nullptr) {
        return;
    }

    const QSignalBlocker blocker(profile_combo_);
    profile_combo_->clear();

    const auto resize_equals = [](const utsure::core::job::EncodeResizeSettings &left,
                                  const utsure::core::job::EncodeResizeSettings &right) {
        return left.mode == right.mode &&
            left.target_height == right.target_height &&
            left.allow_upscale == right.allow_upscale;
    };

    auto current_choices = app_settings_.last_used;
    utsure::core::job::EncodeResizeSettings resize;
    if (is_valid_job_index(selected_job_index_)) {
        const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
        current_choices = {
            .codec = job.video_codec,
            .preset = job.video_preset,
            .crf = job.video_crf,
            .audio_mode = job.audio_mode,
            .audio_bitrate_kbps = job.audio_bitrate_kbps
        };
        resize = job.resize;
    }

    int matching_profile_index = -1;
    for (int index = 0; index < static_cast<int>(app_settings_.encoding_profiles.size()); ++index) {
        const auto &profile = app_settings_.encoding_profiles[static_cast<std::size_t>(index)];
        profile_combo_->addItem(profile.name, index);
        if (matching_profile_index < 0 &&
            profile.encode.codec == current_choices.codec &&
            profile.encode.preset == current_choices.preset &&
            profile.encode.crf == current_choices.crf &&
            profile.encode.audio_mode == current_choices.audio_mode &&
            profile.encode.audio_bitrate_kbps == current_choices.audio_bitrate_kbps &&
            resize_equals(profile.resize, resize)) {
            matching_profile_index = index;
        }
    }

    if (matching_profile_index >= 0) {
        const int combo_index = profile_combo_->findData(matching_profile_index);
        if (combo_index >= 0) {
            profile_combo_->setCurrentIndex(combo_index);
        }
        return;
    }

    profile_combo_->insertItem(0, "Custom", kProfileCustomData);
    profile_combo_->insertSeparator(1);
    profile_combo_->addItem("Save current settings as profile...", kProfileSaveCurrentData);
    profile_combo_->setCurrentIndex(0);
}

void MainWindow::apply_selected_profile() {
    if (!is_valid_job_index(selected_job_index_) || profile_combo_ == nullptr) {
        return;
    }

    const int profile_index = profile_combo_->currentData().toInt();
    if (profile_index < 0 || profile_index >= static_cast<int>(app_settings_.encoding_profiles.size())) {
        return;
    }

    const auto &profile = app_settings_.encoding_profiles[static_cast<std::size_t>(profile_index)];
    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.video_codec = profile.encode.codec;
    job.video_preset = profile.encode.preset;
    job.video_crf = profile.encode.crf;
    job.audio_mode = profile.encode.audio_mode;
    job.audio_bitrate_kbps = profile.encode.audio_bitrate_kbps;
    job.resize = profile.resize;
    app_settings_.last_used_profile = profile.name;
    persist_last_used_encode_choices_from_job(job);

    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("save selected profile", save_error);
    }

    load_selected_job_into_editor();
    if (!job.output_path_manual_override) {
        apply_generated_output_path(selected_job_index_, false);
    }
    refresh_all_views();
}

void MainWindow::handle_profile_combo_activated(const int index) {
    if (profile_combo_ == nullptr || index < 0 || index >= profile_combo_->count()) {
        return;
    }

    const QVariant profile_item_data = profile_combo_->itemData(index);
    if (!profile_item_data.isValid()) {
        refresh_profile_combo();
        return;
    }

    const int profile_data = profile_item_data.toInt();
    if (profile_data == kProfileSaveCurrentData) {
        save_current_settings_as_profile();
        refresh_profile_combo();
        return;
    }
    if (profile_data >= 0) {
        profile_combo_->setCurrentIndex(index);
        apply_selected_profile();
        return;
    }
    refresh_profile_combo();
}

void MainWindow::show_profile_context_menu(const QPoint &position) {
    if (profile_combo_ == nullptr) {
        return;
    }

    const int profile_index = profile_combo_->currentData().toInt();
    if (profile_index < 0 || profile_index >= static_cast<int>(app_settings_.encoding_profiles.size())) {
        return;
    }

    QMenu menu(this);
    auto *update_action = menu.addAction("Update");
    auto *rename_action = menu.addAction("Rename");
    auto *remove_action = menu.addAction("Remove");
    const QAction *selected_action = menu.exec(profile_combo_->mapToGlobal(position));
    if (selected_action == update_action) {
        update_selected_profile();
    } else if (selected_action == rename_action) {
        rename_selected_profile();
    } else if (selected_action == remove_action) {
        delete_selected_profile();
    }
}

void MainWindow::save_current_settings_as_profile() {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    bool accepted = false;
    const QString name =
        QInputDialog::getText(this, "Save Profile", "Profile name", QLineEdit::Normal, QString{}, &accepted)
            .trimmed();
    if (!accepted || name.isEmpty()) {
        return;
    }

    sync_selected_job_from_editor();
    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    AppSettings::EncodingProfile profile{
        .name = name,
        .encode = AppSettings::LastUsedEncodeChoices{
            .codec = job.video_codec,
            .preset = job.video_preset,
            .crf = job.video_crf,
            .audio_mode = job.audio_mode,
            .audio_bitrate_kbps = job.audio_bitrate_kbps
        },
        .resize = job.resize
    };

    const auto existing = std::find_if(
        app_settings_.encoding_profiles.begin(),
        app_settings_.encoding_profiles.end(),
        [&](const AppSettings::EncodingProfile &candidate) {
            return candidate.name.compare(name, Qt::CaseInsensitive) == 0;
        }
    );
    if (existing == app_settings_.encoding_profiles.end()) {
        app_settings_.encoding_profiles.push_back(profile);
    } else {
        *existing = profile;
    }
    app_settings_.last_used_profile = name;
    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("save profile", save_error);
    }
    refresh_profile_combo();
}

void MainWindow::update_selected_profile() {
    if (!is_valid_job_index(selected_job_index_) || profile_combo_ == nullptr) {
        return;
    }

    const int profile_index = profile_combo_->currentData().toInt();
    if (profile_index < 0 || profile_index >= static_cast<int>(app_settings_.encoding_profiles.size())) {
        return;
    }

    auto profile = app_settings_.encoding_profiles.begin() + profile_index;
    sync_selected_job_from_editor();
    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    profile->encode = AppSettings::LastUsedEncodeChoices{
        .codec = job.video_codec,
        .preset = job.video_preset,
        .crf = job.video_crf,
        .audio_mode = job.audio_mode,
        .audio_bitrate_kbps = job.audio_bitrate_kbps
    };
    profile->resize = job.resize;
    app_settings_.last_used_profile = profile->name;
    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("update profile", save_error);
    }
    refresh_profile_combo();
}

void MainWindow::rename_selected_profile() {
    if (profile_combo_ == nullptr) {
        return;
    }

    const int profile_index = profile_combo_->currentData().toInt();
    if (profile_index < 0 || profile_index >= static_cast<int>(app_settings_.encoding_profiles.size())) {
        return;
    }

    auto profile = app_settings_.encoding_profiles.begin() + profile_index;
    const QString old_name = profile->name;
    bool accepted = false;
    const QString new_name = QInputDialog::getText(
        this,
        "Rename Profile",
        "Profile name",
        QLineEdit::Normal,
        old_name,
        &accepted
    ).trimmed();
    if (!accepted || new_name.isEmpty()) {
        return;
    }

    profile->name = new_name;
    if (app_settings_.last_used_profile == old_name) {
        app_settings_.last_used_profile = new_name;
    }
    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("rename profile", save_error);
    }
    refresh_profile_combo();
}

void MainWindow::delete_selected_profile() {
    if (profile_combo_ == nullptr || app_settings_.encoding_profiles.size() <= 1U) {
        return;
    }

    const int profile_index = profile_combo_->currentData().toInt();
    if (profile_index < 0 || profile_index >= static_cast<int>(app_settings_.encoding_profiles.size())) {
        return;
    }

    app_settings_.encoding_profiles.erase(app_settings_.encoding_profiles.begin() + profile_index);
    if (app_settings_.encoding_profiles.empty()) {
        app_settings_.encoding_profiles = AppSettings::default_encoding_profiles();
    }
    app_settings_.last_used_profile = app_settings_.encoding_profiles.front().name;
    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("delete profile", save_error);
    }
    refresh_profile_combo();
}

void MainWindow::show_info_dialog() {
    QMessageBox::information(
        this,
        "utsure",
        QString("Utsure v%1\n\nWindows desktop video encoder with batch queues, FFmpeg media processing, and libassmod subtitle burn-in.")
            .arg(to_qstring(utsure::core::BuildInfo::project_version()))
    );
}

void MainWindow::show_parallel_settings_dialog() {
    if (queue_run_active_) {
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Parallel Batch Encoding");
    dialog.setModal(true);

    auto *layout = new QVBoxLayout(&dialog);
    auto *form_layout = new QFormLayout();

    auto *enable_parallel_check = new QCheckBox("Enable parallel batch encoding", &dialog);
    enable_parallel_check->setChecked(parallel_batch_settings_.enabled);

    auto *job_count_combo = new QComboBox(&dialog);
    auto *usable_threads_value = new QLabel(&dialog);
    auto *threads_per_job_value = new QLabel(&dialog);
    auto *decoder_threads_value = new QLabel(&dialog);
    auto *encoder_threads_value = new QLabel(&dialog);
    auto *workers_per_job_value = new QLabel(&dialog);
    auto *total_threads_value = new QLabel(&dialog);
    auto *buffer_per_job_value = new QLabel(&dialog);

    const std::uint32_t usable_thread_count = parallel_batch_summary_.usable_thread_count;
    auto dialog_summary = parallel_batch_summary_;

    const auto populate_job_count_combo = [&](const utsure::core::job::ParallelBatchSummary &summary, const int preferred_count) {
        const QSignalBlocker blocker(job_count_combo);
        job_count_combo->clear();
        for (const int job_count : summary.valid_job_counts) {
            job_count_combo->addItem(QString::number(job_count), job_count);
        }

        const int selected_index = job_count_combo->findData(preferred_count);
        if (selected_index >= 0) {
            job_count_combo->setCurrentIndex(selected_index);
            return;
        }

        const int fallback_index = job_count_combo->findData(summary.selected_job_count);
        job_count_combo->setCurrentIndex(fallback_index >= 0 ? fallback_index : 0);
    };

    const auto refresh_dialog_summary = [&]() {
        const int requested_job_count = std::max(job_count_combo->currentData().toInt(), 1);
        dialog_summary = utsure::core::job::BatchParallelism::summarize(
            utsure::core::job::ParallelBatchSettings{
                .enabled = enable_parallel_check->isChecked(),
                .requested_job_count = requested_job_count
            },
            usable_thread_count
        );
        populate_job_count_combo(dialog_summary, requested_job_count);
        job_count_combo->setEnabled(enable_parallel_check->isChecked());
        usable_threads_value->setText(QString::number(dialog_summary.usable_thread_count));
        threads_per_job_value->setText(QString::number(dialog_summary.threads_per_job));
        decoder_threads_value->setText(QString::number(dialog_summary.decoder_threads_per_job));
        encoder_threads_value->setText(QString::number(dialog_summary.encoder_threads_per_job));
        workers_per_job_value->setText(
            QString("video %1, subtitle %2")
                .arg(static_cast<qulonglong>(dialog_summary.video_workers_per_job))
                .arg(static_cast<qulonglong>(dialog_summary.subtitle_workers_per_job))
        );
        total_threads_value->setText(
            QString("%1%2")
                .arg(dialog_summary.estimated_total_threads)
                .arg(dialog_summary.estimated_threads_exceed_usable_cores ? " (exceeds usable cores)" : "")
        );
        buffer_per_job_value->setText(QString("%1 frames").arg(dialog_summary.video_frame_queue_depth));
    };

    populate_job_count_combo(dialog_summary, parallel_batch_settings_.requested_job_count);
    form_layout->addRow(QString(), enable_parallel_check);
    form_layout->addRow("Jobs", job_count_combo);
    form_layout->addRow("Usable threads", usable_threads_value);
    form_layout->addRow("Thread budget/job", threads_per_job_value);
    form_layout->addRow("Planned decoder threads/job", decoder_threads_value);
    form_layout->addRow("Planned encoder threads/job", encoder_threads_value);
    form_layout->addRow("Estimated workers/job", workers_per_job_value);
    form_layout->addRow("Estimated total threads", total_threads_value);
    form_layout->addRow("Buffer/job", buffer_per_job_value);
    layout->addLayout(form_layout);

    auto *button_box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(button_box);

    connect(enable_parallel_check, &QCheckBox::toggled, &dialog, [refresh_dialog_summary](bool) { refresh_dialog_summary(); });
    connect(job_count_combo, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, [refresh_dialog_summary](int) {
        refresh_dialog_summary();
    });
    connect(button_box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(button_box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    refresh_dialog_summary();

    if (dialog.exec() != QDialog::Accepted) {
        refresh_parallel_batch_summary();
        return;
    }

    parallel_batch_settings_.enabled = enable_parallel_check->isChecked();
    parallel_batch_settings_.requested_job_count = std::max(job_count_combo->currentData().toInt(), 1);
    refresh_parallel_batch_summary();
    append_session_log(
        QString("[info] Parallel batch encoding %1. Jobs: %2 | Thread budget/job: %3 | Planned decoder/job: %4 | Planned encoder/job: %5 | Estimated video workers/job: %6 | Estimated subtitle workers/job: %7 | Estimated total threads: %8%9 | Buffer/job: %10 frames.")
            .arg(parallel_batch_summary_.enabled ? "enabled" : "disabled")
            .arg(parallel_batch_summary_.selected_job_count)
            .arg(parallel_batch_summary_.threads_per_job)
            .arg(parallel_batch_summary_.decoder_threads_per_job)
            .arg(parallel_batch_summary_.encoder_threads_per_job)
            .arg(static_cast<qulonglong>(parallel_batch_summary_.video_workers_per_job))
            .arg(static_cast<qulonglong>(parallel_batch_summary_.subtitle_workers_per_job))
            .arg(parallel_batch_summary_.estimated_total_threads)
            .arg(parallel_batch_summary_.estimated_threads_exceed_usable_cores ? " (exceeds usable cores)" : "")
            .arg(parallel_batch_summary_.video_frame_queue_depth)
    );
    refresh_toolbar_state();
}

void MainWindow::choose_output_path() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    QString suggested_path = output_path_edit_->text().trimmed();
    if (suggested_path.isEmpty()) {
        suggested_path = job.same_as_input
            ? QFileInfo(job.source_path).dir().absolutePath()
            : job.source_path;
    }

    const QString selected_path = QFileDialog::getSaveFileName(
        this,
        "Choose Output Path",
        suggested_path,
        output_file_filter()
    );
    if (!selected_path.isEmpty()) {
        job.output_path_manual_override = true;
        job.output_path_is_auto = false;
        output_path_edit_->setText(QDir::toNativeSeparators(selected_path));
    }
}

void MainWindow::restore_selected_job_auto_output_path() {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    apply_generated_output_path(selected_job_index_, true);
    refresh_all_views();
}

void MainWindow::choose_subtitle_file() {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    const QString selected_path = QFileDialog::getOpenFileName(
        this,
        "Choose Subtitle File",
        subtitle_path_edit_->text().trimmed(),
        subtitle_file_filter()
    );
    if (!selected_path.isEmpty()) {
        auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
        job.subtitle_manual_override = true;
        subtitle_enable_check_->setChecked(true);
        subtitle_path_edit_->setText(QDir::toNativeSeparators(selected_path));
        append_session_log(
            QString("[info] Subtitle selection for '%1' is now manual: '%2'.")
                .arg(queue_source_display_name(job))
                .arg(QFileInfo(selected_path).fileName())
        );
        apply_automatic_thumbnail_selection(selected_job_index_, false);
    }
}

void MainWindow::restore_selected_job_auto_subtitle_selection() {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    QString decision_summary{};
    apply_automatic_subtitle_selection(selected_job_index_, true, &decision_summary);
    if (!decision_summary.trimmed().isEmpty()) {
        append_session_log("[info] " + decision_summary);
    }
    apply_automatic_thumbnail_selection(selected_job_index_, false);
    refresh_all_views();
}

void MainWindow::choose_intro_clip() {
    const QString selected_path = QFileDialog::getOpenFileName(
        this,
        "Choose Intro Clip",
        intro_path_edit_->text().trimmed(),
        video_file_filter()
    );
    if (!selected_path.isEmpty()) {
        intro_enable_check_->setChecked(true);
        intro_path_edit_->setText(QDir::toNativeSeparators(selected_path));
        persist_intro_outro_settings_from_editor();
    }
}

void MainWindow::choose_intro_music_file() {
    const QString selected_path = QFileDialog::getOpenFileName(
        this,
        "Choose Intro Music",
        intro_music_path_edit_->text().trimmed(),
        "Audio Files (*.aac *.flac *.m4a *.mp3 *.ogg *.opus *.wav);;All Files (*)"
    );
    if (!selected_path.isEmpty()) {
        intro_enable_check_->setChecked(true);
        intro_music_check_->setChecked(true);
        intro_music_path_edit_->setText(QDir::toNativeSeparators(selected_path));
    }
}

void MainWindow::choose_endcard_clip() {
    const QString selected_path = QFileDialog::getOpenFileName(
        this,
        "Choose Endcard Clip",
        endcard_path_edit_->text().trimmed(),
        video_file_filter()
    );
    if (!selected_path.isEmpty()) {
        endcard_enable_check_->setChecked(true);
        endcard_path_edit_->setText(QDir::toNativeSeparators(selected_path));
        persist_intro_outro_settings_from_editor();
    }
}

void MainWindow::choose_endcard_music_file() {
    const QString selected_path = QFileDialog::getOpenFileName(
        this,
        "Choose Endcard Music",
        endcard_music_path_edit_->text().trimmed(),
        "Audio Files (*.aac *.flac *.m4a *.mp3 *.ogg *.opus *.wav);;All Files (*)"
    );
    if (!selected_path.isEmpty()) {
        endcard_enable_check_->setChecked(true);
        endcard_music_check_->setChecked(true);
        endcard_music_path_edit_->setText(QDir::toNativeSeparators(selected_path));
    }
}

void MainWindow::choose_thumbnail_image() {
    const QString selected_path = QFileDialog::getOpenFileName(
        this,
        "Choose Thumbnail Image",
        thumbnail_image_path_edit_->text().trimmed(),
        image_file_filter()
    );
    if (!selected_path.isEmpty()) {
        if (is_valid_job_index(selected_job_index_)) {
            auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
            job.thumbnail_enabled = true;
            job.thumbnail_image_manual_override = true;
            thumbnail_enable_check_->setChecked(true);
        }
        thumbnail_image_path_edit_->setText(QDir::toNativeSeparators(selected_path));
    }
}

void MainWindow::restore_selected_job_auto_thumbnail_selection() {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    QString decision_summary{};
    apply_automatic_thumbnail_selection(selected_job_index_, true, &decision_summary);
    if (!decision_summary.trimmed().isEmpty()) {
        append_session_log("[info] " + decision_summary);
    }
    refresh_all_views();
}

void MainWindow::reset_selected_job_thumbnail_title() {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    if (job.thumbnail_overlay_ass_path.trimmed().isEmpty()) {
        QString decision_summary{};
        apply_automatic_thumbnail_selection(selected_job_index_, true, &decision_summary);
        if (!decision_summary.trimmed().isEmpty()) {
            append_session_log("[info] " + decision_summary);
        }
        refresh_all_views();
        return;
    }

    const auto title_text =
        utsure::core::subtitles::ThumbnailPrerollResolver::extract_utsure_data_text(
            qstring_to_path(job.thumbnail_overlay_ass_path)
        );
    if (!title_text.has_value()) {
        append_session_log("[warning] Thumbnail pre-roll could not reload utsure_data text from thumbnail.ass.");
        return;
    }

    job.thumbnail_title = to_qstring(*title_text);
    job.thumbnail_title_manual_override = false;
    if (thumbnail_title_edit_ != nullptr) {
        const QSignalBlocker blocker(thumbnail_title_edit_);
        thumbnail_title_edit_->setText(job.thumbnail_title);
    }
    refresh_all_views();
}

void MainWindow::handle_queue_selection_changed() {
    if (suppress_queue_table_changes_) {
        return;
    }

    const int current_row = queue_table_->currentRow();
    if (!is_valid_job_index(current_row) || current_row == selected_job_index_) {
        return;
    }

    select_job(current_row);
}

void MainWindow::handle_queue_item_changed(QTableWidgetItem *item) {
    if (item == nullptr || suppress_queue_table_changes_ || item->column() != 0) {
        return;
    }

    const int row = item->row();
    if (row < 0 || row >= static_cast<int>(jobs_.size())) {
        return;
    }

    if (queue_run_active_) {
        refresh_queue_table();
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(row)];
    if (job_is_terminal(job)) {
        if (item->checkState() == Qt::Checked) {
            reset_job_for_rerun(job);
            append_session_log(QString("[info] Reset '%1' back to Ready.").arg(job.source_name));
        }
    } else {
        job.checked = item->checkState() == Qt::Checked;
    }

    refresh_all_views();
}

void MainWindow::handle_queue_rows_moved(
    const QModelIndex &parent,
    const int start,
    const int end,
    const QModelIndex &destination,
    const int row
) {
    (void)parent;
    (void)start;
    (void)end;
    (void)destination;
    (void)row;
    if (suppress_queue_table_changes_ || queue_run_active_ || queue_start_planning_active_ || queue_table_ == nullptr) {
        return;
    }

    std::vector<UiEncodeJob> reordered_jobs{};
    reordered_jobs.reserve(jobs_.size());
    std::set<int> used_indices{};
    for (int table_row = 0; table_row < queue_table_->rowCount(); ++table_row) {
        const auto *item = queue_table_->item(table_row, 0);
        if (item == nullptr) {
            continue;
        }
        bool ok = false;
        const int source_index = item->data(Qt::UserRole).toInt(&ok);
        if (!ok || !is_valid_job_index(source_index) || used_indices.contains(source_index)) {
            continue;
        }
        used_indices.insert(source_index);
        reordered_jobs.push_back(jobs_[static_cast<std::size_t>(source_index)]);
    }
    if (reordered_jobs.size() != jobs_.size()) {
        refresh_queue_table();
        return;
    }

    jobs_ = std::move(reordered_jobs);
    selected_job_index_ = std::clamp(queue_table_->currentRow(), 0, static_cast<int>(jobs_.size()) - 1);
    refresh_queue_order_indices();
    for (auto &job : jobs_) {
        job.queue_order_manual = true;
    }
    recompute_automatic_output_paths_for_queue();
    refresh_all_views();
}

void MainWindow::handle_same_as_input_toggled(const bool enabled) {
    if (loading_selected_job_ || !is_valid_job_index(selected_job_index_)) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.same_as_input = enabled;
    if (job.output_path_manual_override) {
        if (enabled) {
            apply_same_as_input_folder(job);
        }
    } else {
        apply_generated_output_path(selected_job_index_, false);
    }

    const auto selected_rows = selected_queue_job_indices();
    for (const int row : selected_rows) {
        if (row == selected_job_index_ || !is_valid_job_index(row)) {
            continue;
        }
        auto &batch_job = jobs_[static_cast<std::size_t>(row)];
        if (batch_job.state != UiJobState::queued) {
            continue;
        }
        batch_job.same_as_input = enabled;
        if (batch_job.output_path_manual_override) {
            if (enabled) {
                apply_same_as_input_folder(batch_job);
            }
        } else {
            apply_generated_output_path(row, false);
        }
    }
    recompute_automatic_output_paths_for_queue();

    load_selected_job_into_editor();
    refresh_all_views();
}

void MainWindow::handle_preview_toggled(const bool enabled) {
    if (!enabled) {
        pause_preview_playback();
    }

    sync_preview_surface_state();
    refresh_selected_job_preview();
    if (enabled && preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
}

void MainWindow::request_selected_job_preview_frame() {
    if (!preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_) || preview_renderer_controller_ == nullptr) {
        return;
    }

    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    request_preview_frame_for_time(clamp_preview_time_to_job_duration(job, job.current_time_us));
}

void MainWindow::request_preview_frame_for_time(const qint64 requested_time_us) {
    if (!preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_) || preview_renderer_controller_ == nullptr) {
        return;
    }

    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const QString normalized_source_path = job.source_path.trimmed();
    const QString normalized_subtitle_path = job.subtitle_path.trimmed();
    const bool subtitles_enabled = job.subtitle_enabled && !normalized_subtitle_path.isEmpty();
    const QString subtitle_format_hint = subtitles_enabled
        ? subtitle_format_hint_for_path(normalized_subtitle_path)
        : QString("auto");
    const auto [trim_in_us, trim_out_us] = preview_trim_bounds_for_job(job);
    const qint64 bounded_requested_time_us = clamp_preview_time_to_job_duration(job, requested_time_us);
    const bool preview_context_changed =
        preview_requested_job_index_ != selected_job_index_ ||
        preview_requested_trim_in_us_ != 0 ||
        preview_requested_trim_out_us_ != -1 ||
        preview_requested_source_path_ != normalized_source_path ||
        preview_requested_subtitle_enabled_ != subtitles_enabled ||
        preview_requested_subtitle_path_ != normalized_subtitle_path ||
        preview_requested_subtitle_format_hint_ != subtitle_format_hint;

    qCInfo(previewPlaybackLog).noquote()
        << QString(
               "request_preview_frame token=%1 requested=%2 (%3) bounded=%4 (%5) trim_in=%6 trim_out=%7 current=%8 (%9) next=%10 (%11) in_flight=%12 playing=%13 context_changed=%14"
           )
               .arg(preview_request_token_)
               .arg(requested_time_us)
               .arg(format_time_us(requested_time_us))
               .arg(bounded_requested_time_us)
               .arg(format_time_us(bounded_requested_time_us))
               .arg(trim_in_us)
               .arg(trim_out_us)
               .arg(job.current_time_us)
               .arg(format_time_us(job.current_time_us))
               .arg(preview_next_playback_time_us_)
               .arg(format_time_us(std::max<qint64>(preview_next_playback_time_us_, 0)))
               .arg(bool_text(preview_request_in_flight_))
               .arg(bool_text(preview_playing_))
               .arg(bool_text(preview_context_changed));

    if (preview_requested_job_index_ == selected_job_index_ &&
        preview_requested_time_us_ == bounded_requested_time_us &&
        preview_requested_trim_in_us_ == 0 &&
        preview_requested_trim_out_us_ == -1 &&
        preview_requested_source_path_ == normalized_source_path &&
        preview_requested_subtitle_enabled_ == subtitles_enabled &&
        preview_requested_subtitle_path_ == normalized_subtitle_path &&
        preview_requested_subtitle_format_hint_ == subtitle_format_hint) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("request_preview_frame deduped token=%1 requested=%2 (%3) in_flight=%4 playing=%5")
                   .arg(preview_request_token_)
                   .arg(bounded_requested_time_us)
                   .arg(format_time_us(bounded_requested_time_us))
                   .arg(bool_text(preview_request_in_flight_))
                   .arg(bool_text(preview_playing_));
        return;
    }

    if (preview_context_changed) {
        ++preview_request_token_;
    }

    if (preview_context_changed && preview_surface_widget_ != nullptr) {
        preview_surface_widget_->clear_frame();
    }

    preview_requested_job_index_ = selected_job_index_;
    preview_requested_time_us_ = bounded_requested_time_us;
    preview_requested_trim_in_us_ = 0;
    preview_requested_trim_out_us_ = -1;
    preview_requested_source_path_ = normalized_source_path;
    preview_requested_subtitle_enabled_ = subtitles_enabled;
    preview_requested_subtitle_path_ = normalized_subtitle_path;
    preview_requested_subtitle_format_hint_ = subtitle_format_hint;

    qCInfo(previewPlaybackLog).noquote()
        << QString("request_preview_frame dispatch token=%1 requested=%2 (%3)")
               .arg(preview_request_token_)
               .arg(bounded_requested_time_us)
               .arg(format_time_us(bounded_requested_time_us));
    preview_renderer_controller_->request_preview(PreviewFrameRenderRequest{
        .request_token = preview_request_token_,
        .source_path = normalized_source_path,
        .requested_time_us = bounded_requested_time_us,
        .trim_in_us = 0,
        .trim_out_us = std::nullopt,
        .playback_active = preview_playing_,
        .subtitle_enabled = subtitles_enabled,
        .subtitle_path = normalized_subtitle_path,
        .subtitle_format_hint = subtitle_format_hint
    });
}

void MainWindow::clear_preview_surface() {
    if (preview_audio_controller_ != nullptr) {
        preview_audio_controller_->clear();
    }

    ++preview_request_token_;
    preview_request_in_flight_ = false;
    preview_requested_job_index_ = -1;
    preview_requested_time_us_ = -1;
    preview_next_playback_time_us_ = -1;
    preview_audio_start_pending_ = false;
    preview_audio_queued_start_time_us_ = -1;
    preview_requested_trim_in_us_ = 0;
    preview_requested_trim_out_us_ = -1;
    preview_requested_source_path_.clear();
    preview_requested_subtitle_enabled_ = false;
    preview_requested_subtitle_path_.clear();
    preview_requested_subtitle_format_hint_ = "auto";

    if (preview_renderer_controller_ != nullptr) {
        preview_renderer_controller_->clear_cache();
    }
    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->clear_frame();
    }
}

void MainWindow::reset_preview_pipeline_for_trim_change() {
    pause_preview_playback();
}

void MainWindow::queue_preview_audio_for_playback(const UiEncodeJob &job, const qint64 start_time_us) {
    preview_audio_start_pending_ = false;
    preview_audio_queued_start_time_us_ = -1;

    if (preview_audio_controller_ == nullptr) {
        return;
    }

    if (!(job.inspected_source_info.has_value() && job.inspected_source_info->primary_audio_stream.has_value())) {
        preview_audio_controller_->stop_preview();
        return;
    }

    const qint64 bounded_start_time_us = clamp_preview_time_to_job_duration(job, start_time_us);
    const bool preview_audio_started = preview_audio_controller_->start_preview(PreviewAudioPlaybackRequest{
        .source_path = job.source_path.trimmed(),
        .requested_time_us = bounded_start_time_us,
        .trim_in_us = 0,
        .trim_out_us = std::nullopt,
        .source_audio_stream_info = *job.inspected_source_info->primary_audio_stream,
        .defer_output_start = true
    });
    if (!preview_audio_started) {
        qCInfo(previewPlaybackLog) << "queue_preview_audio_for_playback audio path unavailable for the selected source";
        return;
    }

    preview_audio_start_pending_ = true;
    preview_audio_queued_start_time_us_ = bounded_start_time_us;
}

void MainWindow::begin_pending_preview_audio_output(const qint64 frame_time_us) {
    if (!preview_audio_start_pending_) {
        return;
    }

    qCInfo(previewPlaybackLog).noquote()
        << QString("begin_pending_preview_audio_output frame=%1 (%2) queued_start=%3 (%4)")
               .arg(frame_time_us)
               .arg(format_time_us(frame_time_us))
               .arg(preview_audio_queued_start_time_us_)
               .arg(format_time_us(std::max<qint64>(preview_audio_queued_start_time_us_, 0)));

    preview_audio_start_pending_ = false;
    preview_audio_queued_start_time_us_ = -1;
    if (preview_audio_controller_ != nullptr) {
        preview_audio_controller_->start_output();
    }
}

void MainWindow::start_preview_playback() {
    if (!preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_) || preview_playback_timer_ == nullptr) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const qint64 bounded_duration_us = std::max<qint64>(job.duration_us, 0);

    if (job.current_time_us < 0 || job.current_time_us > bounded_duration_us) {
        job.current_time_us = clamp_preview_time_to_job_duration(job, job.current_time_us);
        refresh_trim_controls();
    }

    const bool resume_from_displayed_frame =
        preview_surface_widget_ != nullptr &&
        preview_surface_widget_->has_frame() &&
        job.current_time_us >= 0 &&
        job.current_time_us < bounded_duration_us;
    preview_next_playback_time_us_ = resume_from_displayed_frame
        ? std::clamp<qint64>(job.current_time_us + selected_job_frame_step_us(), 0, bounded_duration_us)
        : std::clamp<qint64>(job.current_time_us, 0, bounded_duration_us);
    preview_playing_ = true;
    queue_preview_audio_for_playback(job, preview_next_playback_time_us_);

    preview_playback_timer_->setInterval(
        std::clamp<int>(static_cast<int>(selected_job_frame_step_us() / 1000), 16, 67)
    );
    preview_playback_timer_->start();
    sync_preview_surface_state();
    qCInfo(previewPlaybackLog).noquote()
        << QString("start_preview_playback token=%1 current=%2 (%3) next=%4 (%5) timer_interval_ms=%6")
               .arg(preview_request_token_)
               .arg(job.current_time_us)
               .arg(format_time_us(job.current_time_us))
               .arg(preview_next_playback_time_us_)
               .arg(format_time_us(preview_next_playback_time_us_))
               .arg(preview_playback_timer_->interval());
    handle_preview_playback_tick();
}

void MainWindow::pause_preview_playback() {
    qCInfo(previewPlaybackLog).noquote()
        << QString("pause_preview_playback token=%1 requested=%2 next=%3 in_flight=%4")
               .arg(preview_request_token_)
               .arg(preview_requested_time_us_)
               .arg(preview_next_playback_time_us_)
               .arg(bool_text(preview_request_in_flight_));
    ++preview_request_token_;
    preview_request_in_flight_ = false;
    preview_requested_time_us_ = -1;
    preview_next_playback_time_us_ = -1;
    preview_playing_ = false;
    preview_audio_start_pending_ = false;
    preview_audio_queued_start_time_us_ = -1;
    if (preview_playback_timer_ != nullptr) {
        preview_playback_timer_->stop();
    }
    if (preview_audio_controller_ != nullptr) {
        preview_audio_controller_->stop_preview();
    }
    sync_preview_surface_state();
}

void MainWindow::stop_preview_playback() {
    pause_preview_playback();
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.current_time_us = clamp_preview_time_to_job_duration(job, 0);
    refresh_trim_controls();
    refresh_selected_job_preview();
}

void MainWindow::sync_preview_surface_state() {
    if (preview_surface_widget_ == nullptr || preview_enabled_check_ == nullptr) {
        return;
    }

    const bool controls_enabled = preview_enabled_check_->isChecked() &&
        is_valid_job_index(selected_job_index_) &&
        jobs_[static_cast<std::size_t>(selected_job_index_)].source_inspection_error.trimmed().isEmpty();
    preview_surface_widget_->set_controls_enabled(controls_enabled);
    preview_surface_widget_->set_playing(preview_playing_);

    if (preview_controls_panel_ != nullptr) {
        preview_controls_panel_->setEnabled(controls_enabled);
    }

    if (preview_play_pause_button_ != nullptr) {
        const QString tooltip = preview_playing_ ? "Pause preview" : "Play preview";
        preview_play_pause_button_->setToolTip(tooltip);
        apply_icon_or_text(
            preview_play_pause_button_,
            preview_playing_ ? ":/icons/pause.png" : ":/icons/play.png",
            preview_playing_ ? "Pause" : "Play",
            QSize(15, 15),
            30,
            24,
            false
        );
        preview_play_pause_button_->setEnabled(controls_enabled);
    }

    if (preview_stop_button_ != nullptr) {
        preview_stop_button_->setEnabled(controls_enabled);
    }

    layout_preview_controls_overlay();
    refresh_preview_footer_visibility();
}

void MainWindow::layout_preview_controls_overlay() {
    if (preview_controls_panel_ == nullptr || preview_surface_widget_ == nullptr) {
        return;
    }

    constexpr int kOverlayMargin = 10;
    const QRect host_rect = preview_surface_widget_->rect();
    const int panel_height = preview_controls_panel_->height();
    const int panel_width = std::max(220, host_rect.width() - (kOverlayMargin * 2));
    preview_controls_panel_->setGeometry(
        kOverlayMargin,
        std::max(kOverlayMargin, host_rect.height() - panel_height - kOverlayMargin),
        panel_width,
        panel_height
    );
    preview_controls_panel_->raise();
}

void MainWindow::refresh_preview_footer_visibility() {
    if (preview_controls_panel_ == nullptr || preview_surface_widget_ == nullptr || preview_enabled_check_ == nullptr) {
        return;
    }

    const bool controls_enabled = preview_enabled_check_->isChecked() &&
        is_valid_job_index(selected_job_index_) &&
        jobs_[static_cast<std::size_t>(selected_job_index_)].source_inspection_error.trimmed().isEmpty();

    bool hover_active = false;
    if (controls_enabled) {
        const QPoint cursor_pos = QCursor::pos();
        hover_active = widget_contains_global_pos(preview_surface_widget_, cursor_pos) ||
            widget_contains_global_pos(preview_controls_panel_, cursor_pos);
    }

    preview_controls_panel_->setEnabled(controls_enabled);
    preview_controls_panel_->setVisible(controls_enabled && hover_active);
    if (controls_enabled && hover_active) {
        layout_preview_controls_overlay();
    }
}

void MainWindow::handle_preview_loading(const quint64 request_token, const qint64 requested_time_us) {
    if (request_token != preview_request_token_ || !preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_)) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("handle_preview_loading ignored token=%1 requested=%2 active_token=%3")
                   .arg(request_token)
                   .arg(requested_time_us)
                   .arg(preview_request_token_);
        return;
    }

    preview_request_in_flight_ = true;
    qCInfo(previewPlaybackLog).noquote()
        << QString("handle_preview_loading token=%1 requested=%2 (%3) request_in_flight=true")
               .arg(request_token)
               .arg(requested_time_us)
               .arg(format_time_us(requested_time_us));
    if (!preview_surface_widget_->has_frame()) {
        preview_surface_widget_->set_placeholder("LOADING PREVIEW");
        preview_time_badge_->setText(format_time_us(requested_time_us));
        return;
    }

    if (!preview_playing_) {
        preview_time_badge_->setText(format_time_us(requested_time_us));
    }
}

void MainWindow::handle_preview_ready(
    const quint64 request_token,
    const qint64 requested_time_us,
    const qint64 frame_time_us,
    const qint64 frame_duration_us,
    const QImage &image
) {
    preview_request_in_flight_ = false;
    qCInfo(previewPlaybackLog).noquote()
        << QString(
               "handle_preview_ready token=%1 requested=%2 (%3) frame_time=%4 (%5) frame_duration=%6 request_in_flight=false"
           )
               .arg(request_token)
               .arg(requested_time_us)
               .arg(format_time_us(requested_time_us))
               .arg(frame_time_us)
               .arg(format_time_us(frame_time_us))
               .arg(frame_duration_us);

    if (request_token != preview_request_token_ || !preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_)) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("handle_preview_ready ignored token=%1 active_token=%2 preview_enabled=%3 valid_job=%4")
                   .arg(request_token)
                   .arg(preview_request_token_)
                   .arg(bool_text(preview_enabled_check_->isChecked()))
                   .arg(bool_text(is_valid_job_index(selected_job_index_)));
        return;
    }

    if (requested_time_us != preview_requested_time_us_) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("handle_preview_ready ignored stale_request requested=%1 active_requested=%2")
                   .arg(requested_time_us)
                   .arg(preview_requested_time_us_);
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const qint64 bounded_duration_us = std::max<qint64>(job.duration_us, 0);
    const qint64 normalized_frame_time_us = std::clamp<qint64>(frame_time_us, 0, bounded_duration_us);
    const qint64 normalized_requested_time_us = std::clamp<qint64>(requested_time_us, 0, bounded_duration_us);
    const qint64 effective_frame_step_us = std::max<qint64>(
        frame_duration_us,
        selected_job_frame_step_us()
    );

    if (preview_playing_) {
        job.current_time_us = normalized_frame_time_us;
        preview_next_playback_time_us_ = std::min(bounded_duration_us, normalized_frame_time_us + effective_frame_step_us);
        if (preview_playback_timer_ != nullptr) {
            preview_playback_timer_->setInterval(
                std::clamp<int>(static_cast<int>(effective_frame_step_us / 1000), 16, 67)
            );
        }
    } else {
        job.current_time_us = normalized_requested_time_us;
        preview_next_playback_time_us_ = -1;
    }

    preview_surface_widget_->set_frame_image(image);
    preview_time_badge_->setText(format_time_us(job.current_time_us));
    refresh_trim_controls();
    begin_pending_preview_audio_output(normalized_frame_time_us);

    qCInfo(previewPlaybackLog).noquote()
        << QString("handle_preview_ready applied current=%1 (%2) next=%3 (%4) timer_interval_ms=%5")
               .arg(job.current_time_us)
               .arg(format_time_us(job.current_time_us))
               .arg(preview_next_playback_time_us_)
               .arg(format_time_us(std::max<qint64>(preview_next_playback_time_us_, 0)))
               .arg(preview_playback_timer_ != nullptr ? preview_playback_timer_->interval() : -1);

    if (preview_playing_ && job.current_time_us >= bounded_duration_us) {
        pause_preview_playback();
    }
}

void MainWindow::handle_preview_failed(
    const quint64 request_token,
    const qint64 requested_time_us,
    const QString &title,
    const QString &detail
) {
    preview_request_in_flight_ = false;
    qCInfo(previewPlaybackLog).noquote()
        << QString("handle_preview_failed token=%1 requested=%2 (%3) title='%4' detail='%5' request_in_flight=false")
               .arg(request_token)
               .arg(requested_time_us)
               .arg(format_time_us(requested_time_us))
               .arg(title, detail);

    if (request_token != preview_request_token_ || !preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_)) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("handle_preview_failed ignored token=%1 active_token=%2 preview_enabled=%3 valid_job=%4")
                   .arg(request_token)
                   .arg(preview_request_token_)
                   .arg(bool_text(preview_enabled_check_->isChecked()))
                   .arg(bool_text(is_valid_job_index(selected_job_index_)));
        return;
    }

    if (requested_time_us != preview_requested_time_us_) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("handle_preview_failed ignored stale_request requested=%1 active_requested=%2")
                   .arg(requested_time_us)
                   .arg(preview_requested_time_us_);
        return;
    }

    pause_preview_playback();
    preview_surface_widget_->set_placeholder(title, detail);
    preview_time_badge_->setText(format_time_us(requested_time_us));
}

void MainWindow::handle_preview_surface_clicked() {
    if (!preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_)) {
        return;
    }

    if (preview_playing_) {
        pause_preview_playback();
        return;
    }

    start_preview_playback();
}

void MainWindow::handle_preview_play_pause_requested() {
    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    handle_preview_surface_clicked();
}

void MainWindow::handle_preview_stop_requested() {
    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    stop_preview_playback();
}

void MainWindow::show_preview_jump_dialog() {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const PreviewJumpTiming timing = preview_jump_timing_for_job(job);

    QDialog dialog(this);
    dialog.setWindowTitle("Jump Preview");
    dialog.setModal(true);
    dialog.setMinimumWidth(380);

    auto *dialog_layout = new QVBoxLayout(&dialog);
    dialog_layout->setContentsMargins(12, 12, 12, 12);
    dialog_layout->setSpacing(8);

    auto *summary_label = new QLabel(
        QString("Range: 00:00:00.000 to %1\nFPS: %2\nTime accepts HH:MM:SS.mmm or HH:MM:SS:FF. Frame entry is 0-based.")
            .arg(format_time_us(std::max<qint64>(job.duration_us, 0)))
            .arg(timing.frame_rate_summary),
        &dialog
    );
    summary_label->setWordWrap(true);
    dialog_layout->addWidget(summary_label);

    auto *form_layout = new QFormLayout();
    form_layout->setContentsMargins(0, 0, 0, 0);
    form_layout->setSpacing(8);

    auto *time_edit = new QLineEdit(format_time_us(job.current_time_us), &dialog);
    time_edit->setPlaceholderText("HH:MM:SS.mmm or HH:MM:SS:FF");
    auto *frame_edit = new QLineEdit(
        QString::number(preview_frame_index_for_time_us(job.current_time_us, timing)),
        &dialog
    );
    frame_edit->setPlaceholderText("0-based frame index");

    form_layout->addRow("Time / TC", time_edit);
    form_layout->addRow("Frame", frame_edit);
    dialog_layout->addLayout(form_layout);

    auto *error_label = new QLabel(&dialog);
    error_label->setWordWrap(true);
    error_label->setStyleSheet("color: #ff9b9b;");
    dialog_layout->addWidget(error_label);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    dialog_layout->addWidget(buttons);

    auto *ok_button = buttons->button(QDialogButtonBox::Ok);
    std::optional<qint64> resolved_target_time_us{job.current_time_us};
    bool syncing_fields = false;

    const auto apply_valid_state = [&](const qint64 target_time_us) {
        resolved_target_time_us = target_time_us;
        error_label->clear();
        if (ok_button != nullptr) {
            ok_button->setEnabled(true);
        }
    };

    const auto apply_invalid_state = [&](const QString &message) {
        resolved_target_time_us.reset();
        error_label->setText(message);
        if (ok_button != nullptr) {
            ok_button->setEnabled(false);
        }
    };

    const auto sync_from_time = [&]() {
        if (syncing_fields) {
            return;
        }

        const auto parsed_time_us = parse_preview_jump_time_text(time_edit->text(), timing);
        if (!parsed_time_us.has_value()) {
            apply_invalid_state("Enter a valid time as HH:MM:SS.mmm, MM:SS.mmm, SS.mmm, or HH:MM:SS:FF.");
            return;
        }

        const qint64 clamped_time_us = clamp_preview_time_to_job_duration(job, *parsed_time_us);
        syncing_fields = true;
        frame_edit->setText(QString::number(preview_frame_index_for_time_us(clamped_time_us, timing)));
        syncing_fields = false;
        apply_valid_state(clamped_time_us);
    };

    const auto sync_from_frame = [&]() {
        if (syncing_fields) {
            return;
        }

        const auto parsed_frame_index = parse_nonnegative_integer_text(frame_edit->text());
        if (!parsed_frame_index.has_value()) {
            apply_invalid_state("Enter a non-negative 0-based frame number.");
            return;
        }

        const qint64 clamped_time_us = clamp_preview_time_to_job_duration(
            job,
            preview_time_us_for_frame_index(*parsed_frame_index, timing)
        );
        syncing_fields = true;
        time_edit->setText(format_time_us(clamped_time_us));
        syncing_fields = false;
        apply_valid_state(clamped_time_us);
    };

    connect(time_edit, &QLineEdit::textEdited, &dialog, [sync_from_time](const QString &) { sync_from_time(); });
    connect(frame_edit, &QLineEdit::textEdited, &dialog, [sync_from_frame](const QString &) { sync_from_frame(); });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    sync_from_time();
    time_edit->selectAll();
    time_edit->setFocus(Qt::OtherFocusReason);

    if (dialog.exec() != QDialog::Accepted || !resolved_target_time_us.has_value()) {
        return;
    }

    jump_selected_job_to_time(*resolved_target_time_us);
}

void MainWindow::jump_selected_job_to_time(const qint64 target_time_us) {
    if (!is_valid_job_index(selected_job_index_)) {
        return;
    }

    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }

    pause_preview_playback();
    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.current_time_us = clamp_preview_time_to_job_duration(job, target_time_us);
    refresh_trim_controls();
    refresh_selected_job_preview();
}

void MainWindow::handle_preview_playback_tick() {
    if (!preview_playing_ || preview_playback_timer_ == nullptr || !preview_enabled_check_->isChecked() || !is_valid_job_index(selected_job_index_)) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("handle_preview_playback_tick stopping playing=%1 timer=%2 preview_enabled=%3 valid_job=%4")
                   .arg(bool_text(preview_playing_))
                   .arg(bool_text(preview_playback_timer_ != nullptr))
                   .arg(bool_text(preview_enabled_check_->isChecked()))
                   .arg(bool_text(is_valid_job_index(selected_job_index_)));
        pause_preview_playback();
        return;
    }

    if (preview_request_in_flight_) {
        qCInfo(previewPlaybackLog).noquote()
            << QString("handle_preview_playback_tick skipped request_in_flight=true token=%1 requested=%2")
                   .arg(preview_request_token_)
                   .arg(preview_requested_time_us_);
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const qint64 bounded_duration_us = std::max<qint64>(job.duration_us, 0);
    qint64 requested_time_us = preview_next_playback_time_us_;

    if (preview_audio_controller_ != nullptr && preview_audio_controller_->is_audio_playing()) {
        const qint64 audio_playback_time_us = preview_audio_controller_->current_playback_time_us();
        if (audio_playback_time_us >= 0) {
            requested_time_us = audio_playback_time_us;
        }
    }

    if (requested_time_us < 0) {
        requested_time_us =
            preview_surface_widget_ != nullptr && preview_surface_widget_->has_frame()
                ? job.current_time_us + selected_job_frame_step_us()
                : job.current_time_us;
    }

    requested_time_us = std::clamp<qint64>(requested_time_us, 0, bounded_duration_us);
    qCInfo(previewPlaybackLog).noquote()
        << QString("handle_preview_playback_tick advancing current=%1 (%2) next=%3 (%4) requested=%5 (%6)")
               .arg(job.current_time_us)
               .arg(format_time_us(job.current_time_us))
               .arg(preview_next_playback_time_us_)
               .arg(format_time_us(std::max<qint64>(preview_next_playback_time_us_, 0)))
               .arg(requested_time_us)
               .arg(format_time_us(requested_time_us));
    if (requested_time_us >= bounded_duration_us) {
        job.current_time_us = bounded_duration_us;
        pause_preview_playback();
        refresh_trim_controls();
        return;
    }

    request_preview_frame_for_time(requested_time_us);
}

void MainWindow::step_selected_job_frame(const int direction) {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    pause_preview_playback();
    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const qint64 frame_step_us = selected_job_frame_step_us();

    job.current_time_us = std::clamp(
        job.current_time_us + (frame_step_us * direction),
        qint64{0},
        std::max<qint64>(job.duration_us, 0)
    );
    refresh_trim_controls();
    refresh_selected_job_preview();
}

void MainWindow::set_selected_job_trim_in() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.trim_in_us = std::min(job.current_time_us, job.trim_out_us);
    job.current_time_us = std::clamp(job.current_time_us, job.trim_in_us, job.trim_out_us);
    reset_preview_pipeline_for_trim_change();
    refresh_trim_controls();
    refresh_selected_job_details();
    refresh_selected_job_preview();
}

void MainWindow::set_selected_job_trim_out() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.trim_out_us = std::max(job.current_time_us, job.trim_in_us);
    job.current_time_us = std::clamp(job.current_time_us, job.trim_in_us, job.trim_out_us);
    reset_preview_pipeline_for_trim_change();
    refresh_trim_controls();
    refresh_selected_job_details();
    refresh_selected_job_preview();
}

void MainWindow::jump_selected_job_to_in() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    pause_preview_playback();
    jobs_[static_cast<std::size_t>(selected_job_index_)].current_time_us =
        preview_trim_bounds_for_job(jobs_[static_cast<std::size_t>(selected_job_index_)]).first;
    refresh_trim_controls();
    refresh_selected_job_preview();
}

void MainWindow::jump_selected_job_to_out() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    pause_preview_playback();
    jobs_[static_cast<std::size_t>(selected_job_index_)].current_time_us =
        preview_trim_bounds_for_job(jobs_[static_cast<std::size_t>(selected_job_index_)]).second;
    refresh_trim_controls();
    refresh_selected_job_preview();
}

void MainWindow::handle_timeline_seek(const qint64 time_us) {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    if (preview_surface_widget_ != nullptr) {
        preview_surface_widget_->setFocus(Qt::OtherFocusReason);
    }
    pause_preview_playback();
    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.current_time_us = clamp_preview_time_to_job_duration(job, time_us);
    refresh_trim_controls();
    refresh_selected_job_preview();
}

void MainWindow::sync_selected_job_from_editor() {
    if (loading_selected_job_ || !is_valid_job_index(selected_job_index_)) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    job.output_name_custom_text = output_name_text_edit_->text().trimmed();
    job.output_path = output_path_edit_->text().trimmed();
    job.subtitle_enabled = subtitle_enable_check_->isChecked();
    job.subtitle_path = subtitle_path_edit_->text().trimmed();
    job.intro_enabled = intro_enable_check_->isChecked();
    job.intro_path = intro_path_edit_->text().trimmed();
    job.intro_music_enabled = intro_music_check_->isChecked();
    job.intro_music_path = intro_music_path_edit_->text().trimmed();
    job.endcard_enabled = endcard_enable_check_->isChecked();
    job.endcard_path = endcard_path_edit_->text().trimmed();
    job.endcard_music_enabled = endcard_music_check_->isChecked();
    job.endcard_music_path = endcard_music_path_edit_->text().trimmed();
    if (thumbnail_enable_check_ != nullptr) {
        job.thumbnail_enabled = thumbnail_enable_check_->isChecked();
        job.thumbnail_image_path = thumbnail_image_path_edit_->text().trimmed();
        job.thumbnail_title = thumbnail_title_edit_->text().trimmed();
    }
    if (video_codec_combo_ != nullptr) {
        job.video_codec = static_cast<utsure::core::media::OutputVideoCodec>(video_codec_combo_->currentData().toInt());
        job.video_preset = preset_combo_->currentText().trimmed();
        job.video_crf = crf_spin_box_->value();
        const int resize_height = resize_preset_combo_->currentData().toInt();
        job.resize = resize_height > 0
            ? utsure::core::job::EncodeResizeSettings{
                .mode = utsure::core::job::EncodeResizeMode::target_height,
                .target_height = resize_height,
                .allow_upscale = false
            }
            : utsure::core::job::EncodeResizeSettings{};
        job.audio_mode = static_cast<utsure::core::media::AudioOutputMode>(audio_format_combo_->currentData().toInt());
        job.audio_bitrate_kbps = audio_quality_combo_->currentData().toInt();
        job.audio_track_display = audio_track_combo_->currentText().trimmed();
        bool stream_index_ok = false;
        const int stream_index = audio_track_combo_->currentData().toInt(&stream_index_ok);
        job.selected_audio_stream_index = stream_index_ok ? std::optional<int>(stream_index) : std::nullopt;
    }
    persist_last_used_encode_choices_from_job(job);
    persist_intro_outro_settings_from_editor();

    if (!job.output_path_manual_override) {
        apply_generated_output_path(selected_job_index_, false);
    }
    if (!job.subtitle_manual_override) {
        apply_automatic_subtitle_selection(selected_job_index_, false);
    }
    if (job.thumbnail_enabled && !job.thumbnail_image_manual_override) {
        apply_automatic_thumbnail_selection(selected_job_index_, false);
    }

    const auto selected_rows = selected_queue_job_indices();
    for (const int row : selected_rows) {
        if (row == selected_job_index_ || !is_valid_job_index(row)) {
            continue;
        }
        auto &batch_job = jobs_[static_cast<std::size_t>(row)];
        if (batch_job.state != UiJobState::queued) {
            continue;
        }
        batch_job.output_name_custom_text = job.output_name_custom_text;
        batch_job.same_as_input = job.same_as_input;
        batch_job.subtitle_enabled = job.subtitle_enabled;
        batch_job.subtitle_path = job.subtitle_path;
        batch_job.subtitle_manual_override = job.subtitle_manual_override;
        batch_job.intro_enabled = job.intro_enabled;
        batch_job.intro_path = job.intro_path;
        batch_job.intro_music_enabled = job.intro_music_enabled;
        batch_job.intro_music_path = job.intro_music_path;
        batch_job.endcard_enabled = job.endcard_enabled;
        batch_job.endcard_path = job.endcard_path;
        batch_job.endcard_music_enabled = job.endcard_music_enabled;
        batch_job.endcard_music_path = job.endcard_music_path;
        batch_job.thumbnail_enabled = job.thumbnail_enabled;
        batch_job.thumbnail_image_path = job.thumbnail_image_path;
        batch_job.thumbnail_title = job.thumbnail_title;
        batch_job.video_codec = job.video_codec;
        batch_job.video_preset = job.video_preset;
        batch_job.video_crf = job.video_crf;
        batch_job.resize = job.resize;
        batch_job.audio_mode = job.audio_mode;
        batch_job.audio_bitrate_kbps = job.audio_bitrate_kbps;
        batch_job.audio_track_display = job.audio_track_display;
        batch_job.selected_audio_stream_index = job.selected_audio_stream_index;
        batch_job.audio_track_manual_override = job.audio_track_manual_override;
        if (!batch_job.output_path_manual_override) {
            apply_generated_output_path(row, false);
        }
    }
    recompute_automatic_output_paths_for_queue();

    if (job.state == UiJobState::queued) {
        job.last_status_message = job_has_minimum_required_fields(job)
            ? "Ready to queue."
            : "Select an output path to make the job runnable.";
    }

    refresh_all_views();
}

void MainWindow::load_selected_job_into_editor() {
    loading_selected_job_ = true;

    if (!is_valid_job_index(selected_job_index_)) {
        output_name_text_edit_->clear();
        output_path_edit_->clear();
        same_as_input_check_->setChecked(true);
        subtitle_enable_check_->setChecked(false);
        subtitle_path_edit_->clear();
        intro_enable_check_->setChecked(app_settings_.intro_enabled);
        intro_path_edit_->setText(app_settings_.last_intro_path);
        intro_music_check_->setChecked(false);
        intro_music_path_edit_->clear();
        endcard_enable_check_->setChecked(app_settings_.outro_enabled);
        endcard_path_edit_->setText(app_settings_.last_outro_path);
        endcard_music_check_->setChecked(false);
        endcard_music_path_edit_->clear();
        if (video_codec_combo_ != nullptr) {
            const int codec_index = video_codec_combo_->findData(static_cast<int>(app_settings_.last_used.codec));
            video_codec_combo_->setCurrentIndex(codec_index >= 0 ? codec_index : 0);
            preset_combo_->setCurrentText(app_settings_.last_used.preset);
            crf_spin_box_->setValue(app_settings_.last_used.crf);
            resize_preset_combo_->setCurrentIndex(0);
            const int audio_mode_index = audio_format_combo_->findData(static_cast<int>(app_settings_.last_used.audio_mode));
            audio_format_combo_->setCurrentIndex(audio_mode_index >= 0 ? audio_mode_index : 0);
            const int audio_quality_index = audio_quality_combo_->findData(app_settings_.last_used.audio_bitrate_kbps);
            audio_quality_combo_->setCurrentIndex(audio_quality_index >= 0 ? audio_quality_index : audio_quality_combo_->findData(192));
            audio_track_combo_->clear();
        }
        if (thumbnail_enable_check_ != nullptr) {
            thumbnail_enable_check_->setChecked(false);
            thumbnail_image_path_edit_->clear();
            thumbnail_title_edit_->clear();
        }
    } else {
        const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
        output_name_text_edit_->setText(job.output_name_custom_text);
        output_path_edit_->setText(job.output_path);
        same_as_input_check_->setChecked(job.same_as_input);
        subtitle_enable_check_->setChecked(job.subtitle_enabled);
        subtitle_path_edit_->setText(job.subtitle_path);
        intro_enable_check_->setChecked(job.intro_enabled);
        intro_path_edit_->setText(job.intro_path);
        intro_music_check_->setChecked(job.intro_music_enabled);
        intro_music_path_edit_->setText(job.intro_music_path);
        endcard_enable_check_->setChecked(job.endcard_enabled);
        endcard_path_edit_->setText(job.endcard_path);
        endcard_music_check_->setChecked(job.endcard_music_enabled);
        endcard_music_path_edit_->setText(job.endcard_music_path);
        if (video_codec_combo_ != nullptr) {
            int codec_index = video_codec_combo_->findData(static_cast<int>(job.video_codec));
            video_codec_combo_->setCurrentIndex(codec_index >= 0 ? codec_index : 0);
            preset_combo_->setCurrentText(job.video_preset);
            crf_spin_box_->setValue(job.video_crf);
            const int resize_index = job.resize.mode == utsure::core::job::EncodeResizeMode::target_height
                ? resize_preset_combo_->findData(job.resize.target_height)
                : 0;
            resize_preset_combo_->setCurrentIndex(resize_index >= 0 ? resize_index : 0);
            int audio_mode_index = audio_format_combo_->findData(static_cast<int>(job.audio_mode));
            audio_format_combo_->setCurrentIndex(audio_mode_index >= 0 ? audio_mode_index : 0);
            int audio_quality_index = audio_quality_combo_->findData(job.audio_bitrate_kbps);
            audio_quality_combo_->setCurrentIndex(audio_quality_index >= 0 ? audio_quality_index : audio_quality_combo_->findData(192));
            refresh_audio_track_combo();
        }
        if (thumbnail_enable_check_ != nullptr) {
            thumbnail_enable_check_->setChecked(job.thumbnail_enabled);
            thumbnail_image_path_edit_->setText(job.thumbnail_image_path);
            thumbnail_title_edit_->setText(job.thumbnail_title);
        }
    }

    loading_selected_job_ = false;
    refresh_editor_state();
}

void MainWindow::select_job(const int index, utsure::core::media::MediaInspectionResult *inspection) {
    if (index != selected_job_index_) {
        pause_preview_playback();
    }

    if (!is_valid_job_index(index)) {
        selected_job_index_ = -1;
        if (queue_table_ != nullptr) {
            const QSignalBlocker blocker(queue_table_);
            queue_table_->clearSelection();
        }
        refresh_all_views();
        return;
    }

    selected_job_index_ = index;
    ensure_job_inspection(index, inspection);
    if (!queue_run_active_) {
        apply_generated_output_path(index, false);
        if (inspection == nullptr) {
            apply_automatic_subtitle_selection(index, false);
        }
        apply_automatic_thumbnail_selection(index, false);
    }

    if (queue_table_ != nullptr && index < queue_table_->rowCount() && queue_table_->currentRow() != index) {
        const QSignalBlocker blocker(queue_table_);
        queue_table_->selectRow(index);
    }

    load_selected_job_into_editor();
    refresh_all_views();
}

void MainWindow::ensure_runner_slot_count(const int slot_count) {
    const int required_slot_count = std::max(slot_count, 1);
    while (static_cast<int>(runner_slots_.size()) < required_slot_count) {
        const int slot_index = static_cast<int>(runner_slots_.size());
        auto *controller = new EncodeJobRunnerController(this);

        connect(controller, &EncodeJobRunnerController::running_changed, this, [this, slot_index](const bool running) {
            handle_runner_running_changed(slot_index, running);
        });
        connect(
            controller,
            &EncodeJobRunnerController::progress_changed,
            this,
            [this, slot_index](const utsure::core::job::EncodeJobProgress &progress) {
                handle_runner_progress(slot_index, progress);
            }
        );
        connect(
            controller,
            &EncodeJobRunnerController::job_finished,
            this,
            [this, slot_index](
                const bool succeeded,
                const bool canceled,
                const QString &status_text,
                const QString &details_text,
                const QString &output_path
            ) {
                handle_runner_finished(slot_index, succeeded, canceled, status_text, details_text, output_path);
            }
        );
        connect(controller, &EncodeJobRunnerController::log_message, this, [this, slot_index](const QString &line) {
            if (slot_index < 0 || slot_index >= static_cast<int>(runner_slots_.size())) {
                append_session_log(line);
                return;
            }

            const int active_job_index = runner_slots_[static_cast<std::size_t>(slot_index)].active_job_index;
            if (active_job_index >= 0 && active_job_index < static_cast<int>(jobs_.size())) {
                append_job_log(active_job_index, line);
                return;
            }

            append_session_log(line);
        });

        runner_slots_.push_back(RunnerSlot{
            .controller = controller
        });
    }
}

void MainWindow::ensure_job_inspection(const int job_index, utsure::core::media::MediaInspectionResult *inspection) {
    if (job_index < 0 || job_index >= static_cast<int>(jobs_.size())) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(job_index)];
    const QString normalized_key = QDir::toNativeSeparators(job.source_path.trimmed());
    if (normalized_key.isEmpty() || job.inspected_source_key == normalized_key) {
        return;
    }

    job.inspected_source_key = normalized_key;
    job.inspected_source_info.reset();
    job.source_inspection_error.clear();
    job.audio_track_manual_override = false;
    job.selected_audio_stream_index.reset();
    const QFileInfo source_file(job.source_path);
    job.input_size_bytes = source_file.exists() ? source_file.size() : -1;

    auto inspection_result = inspection != nullptr
        ? std::move(*inspection)
        : utsure::core::media::MediaInspector::inspect(qstring_to_path(job.source_path));
    if (!inspection_result.succeeded()) {
        job.source_inspection_error = to_qstring(inspection_result.error->message);
        job.audio_track_display = "No source audio detected";
        job.selected_audio_stream_index.reset();
        job.audio_track_manual_override = false;
        if (inspection == nullptr) {
            apply_automatic_subtitle_selection(job_index, false);
            apply_automatic_thumbnail_selection(job_index, false);
        }
        return;
    }

    job.inspected_source_info = std::move(inspection_result.media_source_info);
    if (!job.audio_track_manual_override) {
        job.selected_audio_stream_index = job.inspected_source_info->selected_audio_stream_index;
    } else if (job.selected_audio_stream_index.has_value()) {
        const int selected_index = *job.selected_audio_stream_index;
        const auto selected_stream = std::find_if(
            job.inspected_source_info->audio_streams.begin(),
            job.inspected_source_info->audio_streams.end(),
            [selected_index](const auto &stream) {
                return stream.stream_index == selected_index;
            }
        );
        if (selected_stream == job.inspected_source_info->audio_streams.end()) {
            job.selected_audio_stream_index = job.inspected_source_info->selected_audio_stream_index;
            job.audio_track_manual_override = false;
        }
    }
    job.audio_track_display = format_audio_track_display(*job.inspected_source_info);

    if (job.inspected_source_info->container_duration_microseconds.has_value() &&
        *job.inspected_source_info->container_duration_microseconds > 0) {
        job.duration_us = *job.inspected_source_info->container_duration_microseconds;
        job.trim_out_us = job.duration_us;
    }

    job.current_time_us = std::clamp<qint64>(job.current_time_us, 0, std::max<qint64>(job.duration_us, 0));
    job.trim_in_us = std::clamp<qint64>(job.trim_in_us, 0, std::max<qint64>(job.duration_us, 0));
    job.trim_out_us = std::clamp<qint64>(job.trim_out_us, job.trim_in_us, std::max<qint64>(job.duration_us, 0));
    if (inspection == nullptr) {
        apply_automatic_subtitle_selection(job_index, false);
        apply_automatic_thumbnail_selection(job_index, false);
    }
}

void MainWindow::apply_last_used_settings_to_job(UiEncodeJob &job) const {
    job.video_codec = app_settings_.last_used.codec;
    job.video_preset = app_settings_.last_used.preset;
    job.video_crf = app_settings_.last_used.crf;
    job.audio_mode = app_settings_.last_used.audio_mode;
    job.audio_bitrate_kbps = app_settings_.last_used.audio_bitrate_kbps;
    job.intro_enabled = app_settings_.intro_enabled;
    job.intro_path = app_settings_.last_intro_path;
    job.endcard_enabled = app_settings_.outro_enabled;
    job.endcard_path = app_settings_.last_outro_path;
}

void MainWindow::persist_last_used_encode_choices_from_job(const UiEncodeJob &job) {
    const auto &last = app_settings_.last_used;
    if (last.codec == job.video_codec && last.preset == job.video_preset && last.crf == job.video_crf &&
        last.audio_mode == job.audio_mode && last.audio_bitrate_kbps == job.audio_bitrate_kbps) {
        return;
    }
    app_settings_.remember_encode_choices(AppSettings::LastUsedEncodeChoices{
        .codec = job.video_codec,
        .preset = job.video_preset,
        .crf = job.video_crf,
        .audio_mode = job.audio_mode,
        .audio_bitrate_kbps = job.audio_bitrate_kbps
    });

    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("save encode choices", save_error);
    }
}

void MainWindow::persist_intro_outro_settings_from_editor() {
    if (loading_selected_job_ || intro_enable_check_ == nullptr || intro_path_edit_ == nullptr ||
        endcard_enable_check_ == nullptr || endcard_path_edit_ == nullptr) {
        return;
    }

    const QString intro_path = intro_path_edit_->text().trimmed();
    const bool intro_enabled = intro_enable_check_->isChecked();
    const QString outro_path = endcard_path_edit_->text().trimmed();
    const bool outro_enabled = endcard_enable_check_->isChecked();
    if (app_settings_.last_intro_path == intro_path &&
        app_settings_.intro_enabled == intro_enabled &&
        app_settings_.last_outro_path == outro_path &&
        app_settings_.outro_enabled == outro_enabled) {
        return;
    }

    app_settings_.last_intro_path = intro_path;
    app_settings_.intro_enabled = intro_enabled;
    app_settings_.last_outro_path = outro_path;
    app_settings_.outro_enabled = outro_enabled;

    QString save_error;
    if (!app_settings_.save(app_settings_path_, &save_error)) {
        persist_app_settings_warning("save intro/outro choices", save_error);
    }
}

void MainWindow::persist_app_settings_warning(const QString &context, const QString &detail) {
    append_session_log(QString("[warning] Could not %1: %2").arg(context, detail));
}

void MainWindow::reset_job_for_rerun(UiEncodeJob &job) {
    job.state = UiJobState::queued;
    job.checked = true;
    job.efps_display.clear();
    job.speed_display.clear();
    job.encode_progress_fraction.reset();
    job.elapsed_ms = 0;
    job.remaining_ms = -1;
    job.output_size_bytes = -1;
    job.last_status_message = job_has_minimum_required_fields(job)
        ? "Ready to queue."
        : "Select an output path to make the job runnable.";
    job.last_details_summary.clear();
    job.task_log.clear();
}

void MainWindow::refresh_queue_order_indices() {
    for (int index = 0; index < static_cast<int>(jobs_.size()); ++index) {
        jobs_[static_cast<std::size_t>(index)].queue_order_index = index;
    }
}

void MainWindow::recompute_automatic_output_paths_for_queue() {
    struct Reservation final {
        int job_index{-1};
        utsure::core::job::OutputNamingRequest request{};
        int stored_sequence_number{0};
    };

    std::vector<Reservation> reservations{};
    reservations.reserve(jobs_.size());
    std::vector<std::filesystem::path> manual_paths{};
    manual_paths.reserve(jobs_.size());
    for (int index = 0; index < static_cast<int>(jobs_.size()); ++index) {
        const auto &job = jobs_[static_cast<std::size_t>(index)];
        if (job.output_path_manual_override) {
            if (!job.output_path.trimmed().isEmpty()) {
                manual_paths.push_back(qstring_to_path(job.output_path));
            }
            continue;
        }
        const auto request = build_output_naming_request(job);
        const std::string counter_key =
            utsure::core::job::OutputNaming::sequence_counter_key(request, app_settings_.output_naming);
        reservations.push_back(Reservation{
            .job_index = index,
            .request = request,
            .stored_sequence_number = app_settings_.sequence_counter_value(counter_key)
        });
    }

    std::vector<utsure::core::job::OutputNamingReservationRequest> requests{};
    requests.reserve(reservations.size());
    for (const auto &reservation : reservations) {
        requests.push_back(utsure::core::job::OutputNamingReservationRequest{
            .request = reservation.request,
            .naming_template = app_settings_.output_naming,
            .stored_sequence_number = reservation.stored_sequence_number,
            .excluded_output_paths = manual_paths
        });
    }

    const auto results = utsure::core::job::OutputNaming::reserve_batch(requests);
    for (std::size_t index = 0; index < reservations.size() && index < results.size(); ++index) {
        auto &job = jobs_[static_cast<std::size_t>(reservations[index].job_index)];
        job.output_path = path_to_qstring(results[index].result.output_path);
        job.output_path_is_auto = true;
    }
}

void MainWindow::apply_same_as_input_folder(UiEncodeJob &job) {
    if (!job.same_as_input || job.source_path.trimmed().isEmpty() || job.output_path.trimmed().isEmpty()) {
        return;
    }

    const auto source_path = qstring_to_path(job.source_path);
    auto output_path = qstring_to_path(job.output_path);
    if (source_path.empty() || source_path.parent_path().empty() || output_path.empty()) {
        return;
    }

    std::filesystem::path file_name = output_path.filename();
    if (file_name.empty()) {
        file_name = output_path;
    }
    if (file_name.empty()) {
        return;
    }

    job.output_path = path_to_qstring((source_path.parent_path() / file_name).lexically_normal());
}

void MainWindow::reserve_batch_output_paths_for_jobs(const std::vector<int> &job_indices) {
    struct BatchOutputReservation final {
        int job_index{-1};
        utsure::core::job::OutputNamingRequest request{};
        int stored_sequence_number{0};
    };

    std::vector<BatchOutputReservation> reservations{};
    reservations.reserve(job_indices.size());

    for (const int job_index : job_indices) {
        if (!is_valid_job_index(job_index)) {
            continue;
        }

        const auto &job = jobs_[static_cast<std::size_t>(job_index)];
        if (job.output_path_manual_override) {
            continue;
        }

        const auto naming_request = build_output_naming_request(job);
        const std::string counter_key =
            utsure::core::job::OutputNaming::sequence_counter_key(naming_request, app_settings_.output_naming);
        reservations.push_back(BatchOutputReservation{
            .job_index = job_index,
            .request = naming_request,
            .stored_sequence_number = app_settings_.sequence_counter_value(counter_key)
        });
    }

    std::vector<utsure::core::job::OutputNamingReservationRequest> requests{};
    requests.reserve(reservations.size());
    std::vector<std::filesystem::path> manually_reserved_output_paths{};
    manually_reserved_output_paths.reserve(job_indices.size());
    for (const int job_index : job_indices) {
        if (!is_valid_job_index(job_index)) {
            continue;
        }

        const auto &job = jobs_[static_cast<std::size_t>(job_index)];
        if (job.output_path_manual_override && !job.output_path.trimmed().isEmpty()) {
            manually_reserved_output_paths.push_back(qstring_to_path(job.output_path));
        }
    }
    for (const auto &reservation : reservations) {
        requests.push_back(utsure::core::job::OutputNamingReservationRequest{
            .request = reservation.request,
            .naming_template = app_settings_.output_naming,
            .stored_sequence_number = reservation.stored_sequence_number,
            .excluded_output_paths = manually_reserved_output_paths
        });
    }

    const auto reserved_results = utsure::core::job::OutputNaming::reserve_batch(requests);
    for (std::size_t index = 0; index < reservations.size() && index < reserved_results.size(); ++index) {
        auto &job = jobs_[static_cast<std::size_t>(reservations[index].job_index)];
        job.output_path = path_to_qstring(reserved_results[index].result.output_path);
        job.output_path_is_auto = true;
        app_settings_.set_sequence_counter_value(
            reserved_results[index].sequence_counter_key,
            reserved_results[index].persisted_sequence_number
        );

        if (reservations[index].job_index == selected_job_index_ && output_path_edit_ != nullptr) {
            const QSignalBlocker blocker(output_path_edit_);
            output_path_edit_->setText(job.output_path);
        }
    }

    if (!reserved_results.empty()) {
        QString save_error;
        if (!app_settings_.save(app_settings_path_, &save_error)) {
            persist_app_settings_warning("save sequence counters", save_error);
        }
    }
}

QString MainWindow::generate_output_path_for_job(const UiEncodeJob &job) const {
    const auto request = build_output_naming_request(job);
    const std::string counter_key =
        utsure::core::job::OutputNaming::sequence_counter_key(request, app_settings_.output_naming);
    const auto result = utsure::core::job::OutputNaming::suggest(
        request,
        app_settings_.output_naming,
        app_settings_.sequence_counter_value(counter_key)
    );

    return path_to_qstring(result.output_path);
}

void MainWindow::apply_generated_output_path(const int job_index, const bool force_auto_mode) {
    if (!is_valid_job_index(job_index)) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(job_index)];
    if (force_auto_mode) {
        job.output_path_manual_override = false;
        job.output_path_is_auto = true;
    }
    if (job.output_path_manual_override) {
        return;
    }

    const QString generated_output_path = generate_output_path_for_job(job);
    if (generated_output_path.trimmed().isEmpty()) {
        return;
    }

    job.output_path = generated_output_path;
    job.output_path_is_auto = true;
    if (job_index == selected_job_index_ && output_path_edit_ != nullptr &&
        output_path_edit_->text().trimmed() != generated_output_path) {
        const QSignalBlocker blocker(output_path_edit_);
        output_path_edit_->setText(generated_output_path);
    }
}

void MainWindow::apply_automatic_subtitle_selection(
    const int job_index,
    const bool force_auto_mode,
    QString *decision_summary
) {
    if (decision_summary != nullptr) {
        decision_summary->clear();
    }
    if (!is_valid_job_index(job_index)) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(job_index)];
    if (force_auto_mode) {
        job.subtitle_manual_override = false;
    }
    if (job.subtitle_manual_override) {
        // Manual subtitle selections are per-job user intent. Toshi mode is only
        // an auto-detection refinement and must not replace them on text edits.
        return;
    }

    const auto source_path = qstring_to_path(job.source_path);
    const auto previous_subtitle_path = job.subtitle_path.trimmed();
    const bool had_previous_subtitle = job.subtitle_enabled && !previous_subtitle_path.isEmpty();
    const auto selection_result =
        utsure::core::subtitles::SubtitleAutoSelector::select(source_path);
    if (decision_summary != nullptr) {
        *decision_summary = to_qstring(selection_result.decision_summary);
    }

    const QString selected_text = job.output_name_custom_text.trimmed();
    if (app_settings_.toshi_mode_enabled && !selected_text.isEmpty()) {
        std::optional<std::filesystem::path> current_subtitle_path{};
        if (!previous_subtitle_path.isEmpty()) {
            current_subtitle_path = qstring_to_path(previous_subtitle_path);
        } else if (selection_result.has_selection()) {
            current_subtitle_path = selection_result.selected_candidate->subtitle_path;
        }

        const auto toshi_selection_result =
            utsure::core::subtitles::SubtitleAutoSelector::select_for_selected_text(
                utsure::core::subtitles::SubtitleSelectedTextSelectionRequest{
                    .source_path = source_path,
                    .current_subtitle_path = current_subtitle_path,
                    .selected_text = selected_text.toUtf8().toStdString()
                }
            );
        if (toshi_selection_result.has_selection()) {
            job.subtitle_enabled = true;
            job.subtitle_path = path_to_qstring(toshi_selection_result.selected_candidate->subtitle_path);
            if (decision_summary != nullptr) {
                *decision_summary = to_qstring(toshi_selection_result.decision_summary);
            }
        } else if (had_previous_subtitle) {
            job.subtitle_enabled = true;
            job.subtitle_path = previous_subtitle_path;
            if (decision_summary != nullptr) {
                *decision_summary = to_qstring(toshi_selection_result.decision_summary) +
                    " Keeping the previous subtitle selection.";
            }
        } else if (selection_result.has_selection()) {
            job.subtitle_enabled = true;
            job.subtitle_path = path_to_qstring(selection_result.selected_candidate->subtitle_path);
            if (decision_summary != nullptr) {
                *decision_summary = to_qstring(selection_result.decision_summary);
            }
        } else {
            job.subtitle_enabled = false;
            job.subtitle_path.clear();
            if (decision_summary != nullptr) {
                *decision_summary = to_qstring(toshi_selection_result.decision_summary);
            }
        }
    } else if (selection_result.has_selection()) {
        job.subtitle_enabled = true;
        job.subtitle_path = path_to_qstring(selection_result.selected_candidate->subtitle_path);
    } else {
        job.subtitle_enabled = false;
        job.subtitle_path.clear();
    }

    if (job_index == selected_job_index_ && subtitle_enable_check_ != nullptr && subtitle_path_edit_ != nullptr) {
        const QSignalBlocker enabled_blocker(subtitle_enable_check_);
        const QSignalBlocker path_blocker(subtitle_path_edit_);
        subtitle_enable_check_->setChecked(job.subtitle_enabled);
        subtitle_path_edit_->setText(job.subtitle_path);
    }
}

void MainWindow::apply_automatic_thumbnail_selection(
    const int job_index,
    const bool force_auto_mode,
    QString *decision_summary
) {
    if (decision_summary != nullptr) {
        decision_summary->clear();
    }
    if (!is_valid_job_index(job_index)) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(job_index)];
    if (force_auto_mode) {
        job.thumbnail_enabled = true;
        job.thumbnail_image_manual_override = false;
        job.thumbnail_title_manual_override = false;
    }
    if (!job.thumbnail_enabled || job.thumbnail_image_manual_override) {
        return;
    }
    if (!job.inspected_source_info.has_value() ||
        !job.inspected_source_info->primary_video_stream.has_value() ||
        job.subtitle_path.trimmed().isEmpty()) {
        if (decision_summary != nullptr && job.thumbnail_enabled) {
            *decision_summary = "Thumbnail pre-roll needs an inspected source video and selected subtitle before auto selection.";
        }
        return;
    }

    const auto &video_stream = *job.inspected_source_info->primary_video_stream;
    const auto resolve_result = utsure::core::subtitles::ThumbnailPrerollResolver::resolve(
        utsure::core::subtitles::ThumbnailPrerollResolveRequest{
            .enabled = true,
            .subtitle_path = qstring_to_path(job.subtitle_path),
            .explicit_image_path = std::nullopt,
            .explicit_overlay_ass_path = std::nullopt,
            .required_width = video_stream.width,
            .required_height = video_stream.height
        }
    );
    if (decision_summary != nullptr) {
        *decision_summary = to_qstring(resolve_result.decision_summary);
    }

    if (resolve_result.has_assets()) {
        job.thumbnail_image_path = path_to_qstring(resolve_result.assets->image_path);
        job.thumbnail_overlay_ass_path = path_to_qstring(resolve_result.assets->overlay_ass_path);
        if (!job.thumbnail_title_manual_override) {
            job.thumbnail_title = to_qstring(resolve_result.assets->title_text);
        }
    } else {
        job.thumbnail_image_path.clear();
        job.thumbnail_overlay_ass_path.clear();
        if (!job.thumbnail_title_manual_override) {
            job.thumbnail_title.clear();
        }
    }

    if (job_index == selected_job_index_ &&
        thumbnail_enable_check_ != nullptr &&
        thumbnail_image_path_edit_ != nullptr &&
        thumbnail_title_edit_ != nullptr) {
        const QSignalBlocker enabled_blocker(thumbnail_enable_check_);
        const QSignalBlocker image_blocker(thumbnail_image_path_edit_);
        const QSignalBlocker title_blocker(thumbnail_title_edit_);
        thumbnail_enable_check_->setChecked(job.thumbnail_enabled);
        thumbnail_image_path_edit_->setText(job.thumbnail_image_path);
        thumbnail_title_edit_->setText(job.thumbnail_title);
    }
}

void MainWindow::refresh_all_views() {
    refresh_queue_table();
    refresh_profile_combo();
    refresh_editor_state();
    refresh_selected_job_details();
    refresh_selected_job_preview();
    refresh_trim_controls();
    refresh_task_log_view();
    refresh_session_log_view();
    refresh_toolbar_state();
    refresh_taskbar_progress();
}

void MainWindow::refresh_queue_table() {
    std::vector<int> rows_to_restore = selected_queue_job_indices();
    suppress_queue_table_changes_ = true;
    const QSignalBlocker blocker(queue_table_);
    queue_table_->clearContents();
    queue_table_->setRowCount(static_cast<int>(jobs_.size()));

    for (int row = 0; row < static_cast<int>(jobs_.size()); ++row) {
        const auto &job = jobs_[static_cast<std::size_t>(row)];

        auto *file_item = new QTableWidgetItem(queue_source_display_name(job));
        file_item->setData(Qt::UserRole, row);
        Qt::ItemFlags file_flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
        if (!queue_run_active_ && !queue_start_planning_active_) {
            file_flags |= Qt::ItemIsUserCheckable;
        }
        file_item->setFlags(file_flags);
        file_item->setCheckState(job.checked ? Qt::Checked : Qt::Unchecked);
        file_item->setToolTip(job.source_path);
        file_item->setTextAlignment(Qt::AlignVCenter | Qt::AlignLeft);
        queue_table_->setItem(row, 0, file_item);

        const auto make_item = [](const QString &text, const Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft) {
            auto *item = new QTableWidgetItem(text);
            item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
            item->setTextAlignment(alignment);
            return item;
        };

        queue_table_->setItem(row, 1, make_item(queue_type_display_name(job), Qt::AlignCenter));
        auto *status_item = make_item(format_job_state_display_text(job), Qt::AlignCenter);
        status_item->setForeground(foreground_for_state(job.state));
        status_item->setData(kQueueJobStateRole, static_cast<int>(job.state));
        status_item->setToolTip(job.last_status_message);
        queue_table_->setItem(row, 2, status_item);
        queue_table_->setItem(row, 3, make_item(display_text_or_fallback(job.efps_display, "--"), Qt::AlignCenter));
        queue_table_->setItem(row, 4, make_item(display_text_or_fallback(job.speed_display, "--"), Qt::AlignCenter));
        queue_table_->setItem(row, 5, make_item(queue_output_display_name(job)));
    }

    suppress_queue_table_changes_ = false;

    if (rows_to_restore.empty() && is_valid_job_index(selected_job_index_)) {
        rows_to_restore.push_back(selected_job_index_);
    }
    queue_table_->clearSelection();
    auto *selection_model = queue_table_->selectionModel();
    for (const int row : rows_to_restore) {
        if (row >= 0 && row < queue_table_->rowCount()) {
            if (selection_model != nullptr) {
                selection_model->select(
                    queue_table_->model()->index(row, 0),
                    QItemSelectionModel::Select | QItemSelectionModel::Rows
                );
            }
        }
    }
    if (is_valid_job_index(selected_job_index_) && selected_job_index_ < queue_table_->rowCount()) {
        queue_table_->setCurrentCell(selected_job_index_, 0);
    }
}

void MainWindow::set_encode_controls_locked(const bool locked) {
    const bool has_job = selected_job_index_ >= 0 && selected_job_index_ < static_cast<int>(jobs_.size());
    const bool editable = has_job && !locked;

    output_name_text_edit_->setEnabled(editable);
    output_path_edit_->setEnabled(editable);
    output_auto_button_->setEnabled(editable);
    output_browse_button_->setEnabled(editable);
    same_as_input_check_->setEnabled(editable);

    editor_tabs_->setTabEnabled(1, has_job);
    editor_tabs_->setTabEnabled(2, has_job);
    editor_tabs_->setTabEnabled(3, true);

    subtitle_enable_check_->setEnabled(editable);
    subtitle_path_edit_->setEnabled(editable);
    subtitle_auto_button_->setEnabled(editable);
    subtitle_browse_button_->setEnabled(editable);
    intro_enable_check_->setEnabled(editable);
    intro_path_edit_->setEnabled(editable);
    intro_browse_button_->setEnabled(editable);
    intro_music_check_->setEnabled(editable);
    intro_music_path_edit_->setEnabled(editable && intro_music_check_->isChecked());
    intro_music_browse_button_->setEnabled(editable && intro_music_check_->isChecked());
    endcard_enable_check_->setEnabled(editable);
    endcard_path_edit_->setEnabled(editable);
    endcard_browse_button_->setEnabled(editable);
    endcard_music_check_->setEnabled(editable);
    endcard_music_path_edit_->setEnabled(editable && endcard_music_check_->isChecked());
    endcard_music_browse_button_->setEnabled(editable && endcard_music_check_->isChecked());
    profile_combo_->setEnabled(editable && !app_settings_.encoding_profiles.empty());
    if (video_codec_combo_ != nullptr) {
        const bool audio_quality_enabled = editable &&
            audio_format_combo_->currentData().toInt() ==
                static_cast<int>(utsure::core::media::AudioOutputMode::encode_aac);
        video_codec_combo_->setEnabled(editable);
        preset_combo_->setEnabled(editable);
        crf_spin_box_->setEnabled(editable);
        resize_preset_combo_->setEnabled(editable);
        audio_format_combo_->setEnabled(editable);
        audio_quality_combo_->setEnabled(audio_quality_enabled);
        audio_track_combo_->setEnabled(editable);
    }
    if (thumbnail_enable_check_ != nullptr) {
        thumbnail_enable_check_->setEnabled(editable);
        thumbnail_image_path_edit_->setEnabled(editable && thumbnail_enable_check_->isChecked());
        thumbnail_image_browse_button_->setEnabled(editable && thumbnail_enable_check_->isChecked());
        thumbnail_title_edit_->setEnabled(editable && thumbnail_enable_check_->isChecked());
        thumbnail_auto_button_->setEnabled(editable);
        thumbnail_reset_title_button_->setEnabled(editable && thumbnail_enable_check_->isChecked());
    }
}

void MainWindow::refresh_editor_state() {
    const bool has_job = selected_job_index_ >= 0 && selected_job_index_ < static_cast<int>(jobs_.size());
    set_encode_controls_locked(queue_run_active_ || queue_start_planning_active_);

    if (!has_job && preview_enabled_check_->isChecked()) {
        const QSignalBlocker blocker(preview_enabled_check_);
        preview_enabled_check_->setChecked(false);
    }
    preview_enabled_check_->setEnabled(has_job);
    if (!has_job) {
        pause_preview_playback();
    }
    sync_preview_surface_state();
    if (preview_play_pause_button_ != nullptr) {
        preview_play_pause_button_->setEnabled(has_job);
    }
    if (preview_stop_button_ != nullptr) {
        preview_stop_button_->setEnabled(has_job);
    }
    trim_timeline_widget_->setEnabled(has_job);
    frame_back_button_->setEnabled(has_job);
    frame_forward_button_->setEnabled(has_job);
    set_in_button_->setEnabled(has_job);
    set_out_button_->setEnabled(has_job);
    jump_in_button_->setEnabled(has_job);
    jump_out_button_->setEnabled(has_job);
}

void MainWindow::refresh_selected_job_details() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        detail_status_value_->setText("--");
        detail_elapsed_value_->setText("--");
        detail_remaining_value_->setText("--");
        detail_efps_value_->setText("--");
        detail_speed_value_->setText("--");
        detail_input_size_value_->setText("--");
        detail_output_size_value_->setText("--");
        detail_timeline_value_->setText("Select a queue row.");
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    update_job_file_sizes(job);

    detail_status_value_->setText(format_job_state_display_text(job));
    detail_elapsed_value_->setText(format_duration_ms(job.elapsed_ms));
    detail_remaining_value_->setText(format_duration_ms(job.remaining_ms));
    detail_efps_value_->setText(display_text_or_fallback(job.efps_display, "--"));
    detail_speed_value_->setText(display_text_or_fallback(job.speed_display, "--"));
    detail_input_size_value_->setText(format_file_size(job.input_size_bytes));
    detail_output_size_value_->setText(format_file_size(job.output_size_bytes));
    const QString thumbnail_label = job.thumbnail_enabled ? "Thumb -> " : QString();
    detail_timeline_value_->setText(
        QString("%1Intro -> Main [%2 to %3] -> EndCard")
            .arg(thumbnail_label)
            .arg(format_time_us(job.trim_in_us))
            .arg(format_time_us(job.trim_out_us))
    );
}

void MainWindow::refresh_selected_job_preview() {
    if (preview_surface_widget_ == nullptr) {
        return;
    }

    if (!is_valid_job_index(selected_job_index_)) {
        pause_preview_playback();
        clear_preview_surface();
        sync_preview_surface_state();
        preview_surface_widget_->set_placeholder("PREVIEW OFFLINE", "Select a queue row.");
        preview_time_badge_->setText("00:00:00.000");
        return;
    }

    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];

    if (!preview_enabled_check_->isChecked()) {
        pause_preview_playback();
        clear_preview_surface();
        sync_preview_surface_state();
        preview_surface_widget_->set_placeholder("PREVIEW OFFLINE");
        preview_time_badge_->setText("00:00:00.000");
        return;
    }

    preview_time_badge_->setText(format_time_us(job.current_time_us));

    if (!job.source_inspection_error.isEmpty()) {
        pause_preview_playback();
        clear_preview_surface();
        sync_preview_surface_state();
        preview_surface_widget_->set_placeholder("PREVIEW UNAVAILABLE", job.source_inspection_error);
        return;
    }

    sync_preview_surface_state();
    request_selected_job_preview_frame();
}

void MainWindow::refresh_trim_controls() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        current_time_value_->setText("00:00:00.000");
        trim_in_value_->setText("IN=00:00:00.000");
        trim_out_value_->setText("OUT=00:00:00.000");
        trim_timeline_widget_->set_duration_us(10000000);
        trim_timeline_widget_->set_trim_range_us(0, 10000000);
        trim_timeline_widget_->set_current_time_us(0);
        return;
    }

    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    current_time_value_->setText(format_time_us(job.current_time_us));
    trim_in_value_->setText(QString("IN=%1").arg(format_time_us(job.trim_in_us)));
    trim_out_value_->setText(QString("OUT=%1").arg(format_time_us(job.trim_out_us)));
    trim_timeline_widget_->set_duration_us(std::max<qint64>(job.duration_us, 1));
    trim_timeline_widget_->set_trim_range_us(job.trim_in_us, job.trim_out_us);
    trim_timeline_widget_->set_current_time_us(job.current_time_us);
}

void MainWindow::refresh_task_log_view() {
    if (task_log_view_ == nullptr) {
        return;
    }
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        task_log_summary_label_->setText("Select a job to inspect its task log.");
        set_log_text_preserving_user_scroll(task_log_view_, "No selected task.");
        return;
    }

    const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    task_log_summary_label_->setText(
        QString("Status: %1 | Output: %2")
            .arg(format_job_state_display_text(job))
            .arg(queue_output_display_name(job))
    );
    set_log_text_preserving_user_scroll(
        task_log_view_,
        job.task_log.isEmpty()
            ? QString("No task log for '%1' yet.").arg(queue_source_display_name(job))
            : job.task_log.join('\n')
    );
}

void MainWindow::refresh_session_log_view() {
    if (session_log_view_ == nullptr) {
        return;
    }
    set_log_text_preserving_user_scroll(
        session_log_view_,
        session_log_lines_.isEmpty()
            ? QString("Session log is empty.")
            : session_log_lines_.join('\n')
    );
}

void MainWindow::refresh_parallel_batch_summary() {
    parallel_batch_summary_ = utsure::core::job::BatchParallelism::summarize(parallel_batch_settings_);
    if (parallel_button_ == nullptr) {
        return;
    }

    parallel_button_->setChecked(parallel_batch_summary_.enabled);
    parallel_button_->setToolTip(format_parallel_tooltip());
}

void MainWindow::refresh_toolbar_state() {
    const bool has_job = selected_job_index_ >= 0 && selected_job_index_ < static_cast<int>(jobs_.size());
    const bool queue_busy = queue_run_active_ || queue_start_planning_active_;
    add_button_->setEnabled(!queue_busy && !import_in_progress_);
    remove_button_->setEnabled(!queue_busy && has_job);
    if (parallel_button_ != nullptr) {
        parallel_button_->setEnabled(!queue_busy);
        parallel_button_->setChecked(parallel_batch_summary_.enabled);
        parallel_button_->setToolTip(format_parallel_tooltip());
    }
    priority_combo_->setEnabled(true);
    start_button_->setEnabled(!jobs_.empty() && !queue_busy && !import_in_progress_);
    stop_button_->setEnabled(queue_run_active_);
    update_start_button_visuals();
}

void MainWindow::refresh_audio_track_combo() {
    if (selected_job_index_ < 0 || selected_job_index_ >= static_cast<int>(jobs_.size())) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
    const QSignalBlocker blocker(audio_track_combo_);
    audio_track_combo_->clear();
    if (!job.inspected_source_info.has_value() || job.inspected_source_info->audio_streams.empty()) {
        audio_track_combo_->addItem(job.audio_track_display);
        return;
    }

    int selected_combo_index = 0;
    for (int i = 0; i < static_cast<int>(job.inspected_source_info->audio_streams.size()); ++i) {
        const auto &stream = job.inspected_source_info->audio_streams[static_cast<std::size_t>(i)];
        audio_track_combo_->addItem(format_audio_track_display(stream, i + 1), stream.stream_index);
        if (job.selected_audio_stream_index.has_value() && stream.stream_index == *job.selected_audio_stream_index) {
            selected_combo_index = i;
        }
    }
    audio_track_combo_->setCurrentIndex(selected_combo_index);
    job.audio_track_display = audio_track_combo_->currentText().trimmed();
}

void MainWindow::update_start_button_visuals() {
    if (queue_run_active_ || queue_start_planning_active_) {
        if (!busy_spinner_timer_->isActive()) {
            busy_spinner_timer_->start();
        }
        start_button_->setToolTip(queue_start_planning_active_ ? "Preparing..." : (stop_requested_ ? "Stopping..." : "Encoding..."));
        start_button_->setText(QString{});
        const bool fallback_changed = start_button_->property("iconFallback").toBool();
        start_button_->setProperty("iconFallback", false);
        start_button_->setIconSize(QSize(kBusyRingIconSize, kBusyRingIconSize));
        start_button_->setIcon(make_busy_icon(
            busy_spinner_phase_,
            queue_start_planning_active_
                ? std::nullopt
                : std::optional<double>{current_busy_spinner_progress_fraction()}
        ));
        start_button_->setMinimumWidth(30);
        start_button_->setMaximumWidth(30);
        start_button_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        start_button_->setToolButtonStyle(Qt::ToolButtonIconOnly);
        if (fallback_changed) {
            refresh_widget_style(start_button_);
        }
        return;
    }

    busy_spinner_timer_->stop();
    busy_spinner_phase_ = 0;
    start_button_->setToolTip("Start checked jobs");
    apply_icon_or_text(start_button_, ":/icons/play.png", "Start", QSize(16, 16), 30, 30, true);
}

void MainWindow::refresh_taskbar_progress() {
    if (queue_start_planning_active_) {
        taskbar_progress_.update(this, utsure::app::TaskbarProgressState::indeterminate);
        taskbar_progress_visible_ = true;
        return;
    }

    const auto fraction = current_taskbar_progress_fraction();
    if (!fraction.has_value()) {
        if (taskbar_progress_visible_) {
            taskbar_progress_.update(this, utsure::app::TaskbarProgressState::none);
            taskbar_progress_visible_ = false;
        }
        return;
    }

    taskbar_progress_.update(
        this,
        stop_requested_ ? utsure::app::TaskbarProgressState::paused : utsure::app::TaskbarProgressState::normal,
        fraction
    );
    taskbar_progress_visible_ = true;
}

void MainWindow::advance_busy_spinner() {
    if (!queue_run_active_ && !queue_start_planning_active_) {
        return;
    }

    busy_spinner_phase_ = (busy_spinner_phase_ + 1) % 12;
    start_button_->setIcon(make_busy_icon(
        busy_spinner_phase_,
        queue_start_planning_active_
            ? std::nullopt
            : std::optional<double>{current_busy_spinner_progress_fraction()}
    ));
    refresh_selected_job_details();
}

void MainWindow::set_source_drop_overlay_visible(const bool visible) {
    if (source_drop_overlay_ == nullptr) {
        if (!visible) {
            return;
        }
        source_drop_overlay_ = new SourceDropOverlayWidget(centralWidget());
    }

    if (!visible) {
        source_drop_overlay_->hide();
        return;
    }

    update_source_drop_overlay_geometry();
    source_drop_overlay_->show();
    source_drop_overlay_->raise();
}

void MainWindow::update_source_drop_overlay_geometry() {
    if (source_drop_overlay_ == nullptr || centralWidget() == nullptr) {
        return;
    }

    source_drop_overlay_->setGeometry(centralWidget()->rect());
}

void MainWindow::start_encode_queue() {
    if (import_in_progress_ || queue_run_active_ || queue_start_planning_active_ || any_runner_slot_running()) {
        return;
    }

    persist_intro_outro_settings_from_editor();
    planned_queue_jobs_.clear();
    queue_cursor_ = 0;
    stop_requested_ = false;
    queue_stop_due_to_failure_ = false;

    std::vector<int> checked_job_indices{};
    checked_job_indices.reserve(jobs_.size());
    for (int index = 0; index < static_cast<int>(jobs_.size()); ++index) {
        if (!jobs_[static_cast<std::size_t>(index)].checked) {
            continue;
        }

        ensure_job_inspection(index);
        checked_job_indices.push_back(index);
    }

    reserve_batch_output_paths_for_jobs(checked_job_indices);
    refresh_parallel_batch_summary();

    std::vector<CandidateBatchJob> candidate_jobs{};
    candidate_jobs.reserve(checked_job_indices.size());
    for (int index = 0; index < static_cast<int>(jobs_.size()); ++index) {
        auto &job = jobs_[static_cast<std::size_t>(index)];
        if (!job.checked) {
            continue;
        }

        QString build_error{};
        auto built_job = build_job_from_entry(index, build_error);
        if (!built_job.has_value()) {
            job.last_status_message = build_error;
            append_job_log(index, "[error] " + build_error);
            continue;
        }

        utsure::core::job::BatchParallelism::apply_execution_settings(*built_job, parallel_batch_summary_);

        append_job_log(index, "[info] Validating job before queue start.");
        job.last_status_message = "Preparing encode...";
        candidate_jobs.push_back(CandidateBatchJob{
            .job_index = index,
            .job = *built_job
        });
    }

    if (candidate_jobs.empty()) {
        append_session_log("[warning] No checked jobs were runnable.");
        refresh_all_views();
        return;
    }

    queue_start_planning_active_ = true;
    append_session_log("[info] Preparing checked jobs before queue start.");
    refresh_all_views();

    const QPointer<MainWindow> window(this);
    QThreadPool::globalInstance()->start(QRunnable::create(
        [window, candidate_jobs = std::move(candidate_jobs)]() mutable {
            std::vector<PreflightedBatchJob> preflighted_jobs{};
            preflighted_jobs.reserve(candidate_jobs.size());
            for (auto &candidate : candidate_jobs) {
                auto preflight = utsure::core::job::EncodeJobPreflight::inspect(candidate.job);
                preflighted_jobs.push_back(PreflightedBatchJob{
                    .job_index = candidate.job_index,
                    .job = std::move(candidate.job),
                    .preflight = std::move(preflight)
                });
            }

            if (window == nullptr) {
                return;
            }
            QMetaObject::invokeMethod(
                window.data(),
                [window, preflighted_jobs = std::move(preflighted_jobs)]() mutable {
                    if (window != nullptr) {
                        window->handle_preflighted_queue_jobs(std::move(preflighted_jobs));
                    }
                },
                Qt::QueuedConnection
            );
        }
    ));
}

void MainWindow::handle_preflighted_queue_jobs(std::vector<MainWindow::PreflightedBatchJob> preflighted_jobs) {
    if (!queue_start_planning_active_) {
        return;
    }

    queue_start_planning_active_ = false;
    QHash<QString, int> reserved_output_paths{};

    for (auto &preflighted_job : preflighted_jobs) {
        if (!is_valid_job_index(preflighted_job.job_index)) {
            continue;
        }

        auto &job = jobs_[static_cast<std::size_t>(preflighted_job.job_index)];
        for (const auto &issue : preflighted_job.preflight.issues) {
            append_job_log(preflighted_job.job_index, format_preflight_issue(issue));
        }

        if (!preflighted_job.preflight.can_start_encode()) {
            const auto first_error = std::find_if(
                preflighted_job.preflight.issues.begin(),
                preflighted_job.preflight.issues.end(),
                [](const utsure::core::job::EncodeJobPreflightIssue &issue) {
                    return issue.severity == utsure::core::job::EncodeJobPreflightIssueSeverity::error;
                }
            );
            job.last_status_message = first_error != preflighted_job.preflight.issues.end()
                ? to_qstring(first_error->message)
                : "Job is not ready to start.";
            continue;
        }

        const QString normalized_output_key =
            normalized_output_path_key(path_to_qstring(preflighted_job.job.output.output_path));
        if (!normalized_output_key.isEmpty() && reserved_output_paths.contains(normalized_output_key)) {
            job.last_status_message = "Output path conflicts with another queued job.";
            append_job_log(preflighted_job.job_index, "[error] Output path conflicts with another queued job in this batch.");
            continue;
        }

        if (preflighted_job.preflight.requires_output_overwrite_confirmation()) {
            const auto response = QMessageBox::question(
                this,
                "Overwrite Existing Output?",
                QString("'%1' already exists.\n\nOverwrite it?")
                    .arg(QDir::toNativeSeparators(path_to_qstring(preflighted_job.job.output.output_path)))
            );
            if (response != QMessageBox::Yes) {
                append_job_log(preflighted_job.job_index, "[warning] Overwrite declined. The job was skipped.");
                continue;
            }
        }

        job.last_status_message = "Queued for batch encode.";
        if (!normalized_output_key.isEmpty()) {
            reserved_output_paths.insert(normalized_output_key, preflighted_job.job_index);
        }
        planned_queue_jobs_.push_back(PlannedBatchJob{
            .job_index = preflighted_job.job_index,
            .job = std::move(preflighted_job.job)
        });
    }

    if (planned_queue_jobs_.empty()) {
        append_session_log("[warning] No checked jobs were runnable.");
        refresh_all_views();
        return;
    }

    queue_quarantine_baseline_ = EncodeJobRunnerController::quarantined_worker_count();
    queue_run_active_ = true;
    ensure_runner_slot_count(configured_parallel_job_count());
    QString memory_suffix = " | RSS unavailable | Peak RSS unavailable";
    if (const auto memory = sample_process_memory(); memory.has_value()) {
        memory_suffix = QString(" | Current RSS: %1 bytes | Peak RSS: %2 bytes")
            .arg(static_cast<qulonglong>(memory->rss_bytes))
            .arg(static_cast<qulonglong>(memory->peak_rss_bytes));
    }
    append_session_log(
        QString("[info] Starting queue with %1 job(s). Parallel %2 | Active jobs: %3 | Usable cores: %4 | Thread budget/job: %5 | Planned decoder/job: %6 | Planned encoder/job: %7 | Estimated video workers/job: %8 | Estimated subtitle workers/job: %9 | Estimated total threads: %10%11 | Buffer/job: %12 frames%13")
            .arg(planned_queue_jobs_.size())
            .arg(parallel_batch_summary_.enabled ? "On" : "Off")
            .arg(parallel_batch_summary_.selected_job_count)
            .arg(parallel_batch_summary_.usable_thread_count)
            .arg(parallel_batch_summary_.threads_per_job)
            .arg(parallel_batch_summary_.decoder_threads_per_job)
            .arg(parallel_batch_summary_.encoder_threads_per_job)
            .arg(static_cast<qulonglong>(parallel_batch_summary_.video_workers_per_job))
            .arg(static_cast<qulonglong>(parallel_batch_summary_.subtitle_workers_per_job))
            .arg(parallel_batch_summary_.estimated_total_threads)
            .arg(parallel_batch_summary_.estimated_threads_exceed_usable_cores ? " (exceeds usable cores)" : "")
            .arg(parallel_batch_summary_.video_frame_queue_depth)
            .arg(memory_suffix)
    );
    refresh_all_views();
    start_available_queued_jobs();
}

void MainWindow::start_available_queued_jobs() {
    if (!queue_run_active_) {
        return;
    }

    const std::size_t quarantine_count = EncodeJobRunnerController::quarantined_worker_count();
    if (quarantine_count > queue_quarantine_baseline_) {
        queue_stop_due_to_failure_ = true;
        append_session_log(
            QString("[error] Encode worker quarantine increased during queue run; stopping further dispatch. Quarantine count: %1 (baseline %2).")
                .arg(static_cast<qulonglong>(quarantine_count))
                .arg(static_cast<qulonglong>(queue_quarantine_baseline_))
        );
        stop_encode_queue();
        return;
    }

    ensure_runner_slot_count(configured_parallel_job_count());
    while (!stop_requested_) {
        const int slot_index = find_free_runner_slot_index();
        if (slot_index < 0 || queue_cursor_ >= static_cast<int>(planned_queue_jobs_.size())) {
            break;
        }

        auto &slot = runner_slots_[static_cast<std::size_t>(slot_index)];
        auto &planned_job = planned_queue_jobs_[static_cast<std::size_t>(queue_cursor_++)];
        if (!is_valid_job_index(planned_job.job_index) || slot.controller == nullptr) {
            continue;
        }

        planned_job.job.execution.process_priority = current_worker_priority();

        auto &job = jobs_[static_cast<std::size_t>(planned_job.job_index)];
        job.state = UiJobState::starting;
        job.encode_progress_fraction = 0.0;
        job.last_status_message = "Starting...";
        job.elapsed_ms = 0;
        job.remaining_ms = -1;
        job.efps_display.clear();
        job.speed_display.clear();

        slot.active_job_index = planned_job.job_index;
        slot.notification_run_id = job_notification_tracker_.begin_job_run();
        slot.elapsed_timer.restart();
        slot.elapsed_valid = true;

        if (configured_parallel_job_count() == 1) {
            select_job(planned_job.job_index);
        }

        QString slot_memory_suffix = "RSS unavailable | Peak RSS unavailable";
        if (const auto memory = sample_process_memory(); memory.has_value()) {
            slot_memory_suffix = QString("Current RSS: %1 bytes | Peak RSS: %2 bytes")
                .arg(static_cast<qulonglong>(memory->rss_bytes))
                .arg(static_cast<qulonglong>(memory->peak_rss_bytes));
        }
        append_job_log(
            planned_job.job_index,
            QString("[info] Starting encode job. Runner slot: %1 | Job index: %2 | Active jobs: %3 | Planned decoder/job: %4 | Planned encoder/job: %5 | Estimated video workers/job: %6 | Estimated subtitle workers/job: %7 | Estimated total threads: %8%9 | %10")
                .arg(slot_index)
                .arg(planned_job.job_index)
                .arg(parallel_batch_summary_.selected_job_count)
                .arg(parallel_batch_summary_.decoder_threads_per_job)
                .arg(parallel_batch_summary_.encoder_threads_per_job)
                .arg(static_cast<qulonglong>(parallel_batch_summary_.video_workers_per_job))
                .arg(static_cast<qulonglong>(parallel_batch_summary_.subtitle_workers_per_job))
                .arg(parallel_batch_summary_.estimated_total_threads)
                .arg(parallel_batch_summary_.estimated_threads_exceed_usable_cores ? " (exceeds usable cores)" : "")
                .arg(slot_memory_suffix)
        );
        if (!slot.controller->start_job(planned_job.job)) {
            job.state = UiJobState::failed;
            job.checked = false;
            job.last_status_message = "Encode failed to start.";
            job.last_details_summary = "The encode runner refused to accept the selected job.";
            append_job_log(planned_job.job_index, "[error] Encode runner refused to start the queued job.");
            present_job_terminal_notification(
                planned_job.job_index,
                slot.notification_run_id,
                false,
                job.last_status_message,
                job.output_path
            );
            slot.active_job_index = -1;
            slot.notification_run_id = 0;
            slot.elapsed_valid = false;
            continue;
        }
        job.state = UiJobState::running;
        job.last_status_message = "Encoding...";
    }

    if (!stop_requested_ && queue_cursor_ >= static_cast<int>(planned_queue_jobs_.size()) && active_runner_count() == 0) {
        append_session_log("[info] Queue completed.");
        finish_queue_run();
        return;
    }

    refresh_all_views();
}

void MainWindow::stop_encode_queue() {
    if (!queue_run_active_) {
        return;
    }

    stop_requested_ = true;
    append_session_log(
        queue_stop_due_to_failure_
            ? "[error] Queue entered a failed state. Canceling active jobs and leaving queued jobs pending."
            : "[warning] Stop requested. Canceling active jobs and leaving queued jobs pending."
    );
    for (auto &slot : runner_slots_) {
        if (slot.controller == nullptr || !slot.controller->is_running()) {
            continue;
        }

        if (slot.active_job_index >= 0 && slot.active_job_index < static_cast<int>(jobs_.size())) {
            jobs_[static_cast<std::size_t>(slot.active_job_index)].state = UiJobState::cancel_requested;
            jobs_[static_cast<std::size_t>(slot.active_job_index)].last_status_message = "Cancel requested.";
            append_job_log(
                slot.active_job_index,
                queue_stop_due_to_failure_
                    ? "[warning] Cancel requested because the queue entered a failed state."
                    : "[warning] Cancel requested by user."
            );
        }

        slot.controller->cancel_job();
    }

    refresh_toolbar_state();
    refresh_taskbar_progress();

    if (active_runner_count() == 0) {
        append_session_log("[warning] Queue stopped.");
        finish_queue_run();
    }
}

void MainWindow::finish_queue_run() {
    queue_run_active_ = false;
    stop_requested_ = false;
    queue_stop_due_to_failure_ = false;
    planned_queue_jobs_.clear();
    queue_cursor_ = 0;
    queue_quarantine_baseline_ = EncodeJobRunnerController::quarantined_worker_count();
    for (auto &slot : runner_slots_) {
        slot.active_job_index = -1;
        slot.notification_run_id = 0;
        slot.elapsed_valid = false;
    }
    refresh_all_views();
}

void MainWindow::present_job_terminal_notification(
    const int job_index,
    const quint64 job_run_id,
    const bool succeeded,
    const QString &status_text,
    const QString &output_path
) {
    if (!job_notification_tracker_.claim_terminal(job_run_id) || shutting_down_ || !is_valid_job_index(job_index)) {
        return;
    }

    const auto &job = jobs_[static_cast<std::size_t>(job_index)];
    QString failure_summary = status_text.simplified();
    constexpr qsizetype kMaximumFailureSummaryLength = 160;
    if (failure_summary.size() > kMaximumFailureSummaryLength) {
        failure_summary = failure_summary.left(kMaximumFailureSummaryLength - 1) + QStringLiteral("\u2026");
    }

    if (forced_queue_notification_ == nullptr) {
        forced_queue_notification_ = new utsure::app::ForcedQueueNotification(this);
        forced_queue_notification_->set_open_logs_handler([this]() {
            if (!shutting_down_ && editor_tabs_ != nullptr && logs_tab_ != nullptr) {
                editor_tabs_->setCurrentWidget(logs_tab_);
            }
        });
        forced_queue_notification_->set_log_handler([this](const QString &line) {
            if (!shutting_down_) {
                append_session_log(line);
            }
        });
    }
    forced_queue_notification_->present(utsure::app::JobTerminalNotificationData{
        .run_id = job_run_id,
        .outcome = succeeded ? utsure::app::JobTerminalNotificationOutcome::succeeded
                             : utsure::app::JobTerminalNotificationOutcome::failed,
        .job_display_name = queue_source_display_name(job),
        .output_path = QDir::toNativeSeparators(output_path.trimmed()),
        .failure_summary = succeeded ? QString{} : failure_summary
    });
}

void MainWindow::append_session_log(const QString &line) {
    const QString log_line = QString("%1 %2").arg(QTime::currentTime().toString("HH:mm:ss"), line);
    session_log_lines_.push_back(log_line);
    if (session_log_view_ != nullptr) {
        if (session_log_lines_.size() == 1 && session_log_view_->toPlainText() == "Session log is empty.") {
            session_log_view_->clear();
        }
        append_log_line_preserving_user_scroll(session_log_view_, log_line);
    }
}

void MainWindow::append_job_log(const int job_index, const QString &line, const bool mirror_to_session) {
    if (job_index < 0 || job_index >= static_cast<int>(jobs_.size())) {
        return;
    }

    jobs_[static_cast<std::size_t>(job_index)].task_log.push_back(line);
    if (mirror_to_session) {
        append_session_log(status_prefix_for_session(jobs_[static_cast<std::size_t>(job_index)].source_name, line));
    }

    if (job_index == selected_job_index_) {
        if (task_log_view_ != nullptr) {
            const QString current_text = task_log_view_->toPlainText();
            if (jobs_[static_cast<std::size_t>(job_index)].task_log.size() == 1 &&
                (current_text == "No selected task." || current_text.startsWith("No task log for '"))) {
                task_log_view_->clear();
            }
            append_log_line_preserving_user_scroll(task_log_view_, line);
        }
        if (task_log_summary_label_ != nullptr) {
            const auto &job = jobs_[static_cast<std::size_t>(selected_job_index_)];
            task_log_summary_label_->setText(
                QString("Status: %1 | Output: %2")
                    .arg(format_job_state_display_text(job))
                    .arg(queue_output_display_name(job))
            );
        }
    }
}

void MainWindow::update_job_progress(
    const int job_index,
    const QElapsedTimer *elapsed_timer,
    const bool elapsed_valid,
    const utsure::core::job::EncodeJobProgress &progress
) {
    if (job_index < 0 || job_index >= static_cast<int>(jobs_.size())) {
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(job_index)];
    if (elapsed_valid && elapsed_timer != nullptr) {
        job.elapsed_ms = elapsed_timer->elapsed();
    }

    if (progress.encoded_video_duration_us.has_value()) {
        job.current_time_us = std::clamp<qint64>(
            *progress.encoded_video_duration_us,
            0,
            std::max<qint64>(job.duration_us, 0)
        );
    }

    if (progress.stage == utsure::core::job::EncodeJobStage::completed) {
        job.efps_display = progress.encoded_fps.has_value() && *progress.encoded_fps > 0.0
            ? QString::number(*progress.encoded_fps, 'f', 1)
            : QString{};
        job.speed_display = progress.encoded_speed.has_value() && *progress.encoded_speed > 0.0
            ? QString("%1x").arg(QString::number(*progress.encoded_speed, 'f', 2))
            : QString{};
    } else if (progress.encoded_fps.has_value() && *progress.encoded_fps > 0.0) {
        job.efps_display = QString::number(*progress.encoded_fps, 'f', 1);
        if (progress.encoded_speed.has_value() && *progress.encoded_speed > 0.0) {
            job.speed_display = QString("%1x").arg(QString::number(*progress.encoded_speed, 'f', 2));
        } else if (job.inspected_source_info.has_value() && job.inspected_source_info->primary_video_stream.has_value()) {
            const double source_fps = rational_to_double(job.inspected_source_info->primary_video_stream->average_frame_rate);
            if (source_fps > 0.0) {
                job.speed_display = QString("%1x").arg(QString::number(*progress.encoded_fps / source_fps, 'f', 1));
            }
        }
    }

    if (const auto progress_fraction = encode_progress_fraction_for(progress); progress_fraction.has_value()) {
        job.encode_progress_fraction = *progress_fraction;
    }

    const double fraction = clamp_progress_fraction(job.encode_progress_fraction.value_or(0.0));
    if (fraction > 0.0 && fraction < 1.0 && job.elapsed_ms > 0) {
        job.remaining_ms = static_cast<qint64>(
            std::llround((static_cast<double>(job.elapsed_ms) * (1.0 - fraction)) / fraction)
        );
    } else if (fraction >= 1.0) {
        job.remaining_ms = 0;
    }

    job.last_status_message = progress.message.empty() ? "Encoding..." : to_qstring(progress.message);
    refresh_all_views();
}

void MainWindow::update_job_file_sizes(UiEncodeJob &job) {
    const QFileInfo source_info(job.source_path);
    job.input_size_bytes = source_info.exists() ? source_info.size() : -1;

    const QFileInfo output_info(job.output_path);
    job.output_size_bytes = output_info.isFile() ? output_info.size() : -1;
}

void MainWindow::handle_runner_running_changed(const int /*slot_index*/, const bool /*running*/) {
    refresh_all_views();
}

void MainWindow::handle_runner_progress(
    const int slot_index,
    const utsure::core::job::EncodeJobProgress &progress
) {
    if (slot_index < 0 || slot_index >= static_cast<int>(runner_slots_.size())) {
        return;
    }

    const auto &slot = runner_slots_[static_cast<std::size_t>(slot_index)];
    update_job_progress(slot.active_job_index, &slot.elapsed_timer, slot.elapsed_valid, progress);
}

void MainWindow::handle_runner_finished(
    const int slot_index,
    const bool succeeded,
    const bool canceled,
    const QString &status_text,
    const QString &details_text,
    const QString &output_path
) {
    if (slot_index < 0 || slot_index >= static_cast<int>(runner_slots_.size())) {
        if (stop_requested_ && active_runner_count() == 0) {
            append_session_log("[warning] Queue stopped.");
            finish_queue_run();
        }
        return;
    }

    auto &slot = runner_slots_[static_cast<std::size_t>(slot_index)];
    const int job_index = slot.active_job_index;
    if (job_index < 0 || job_index >= static_cast<int>(jobs_.size())) {
        static_cast<void>(job_notification_tracker_.claim_terminal(slot.notification_run_id));
        slot.active_job_index = -1;
        slot.notification_run_id = 0;
        slot.elapsed_valid = false;
        if (stop_requested_ && active_runner_count() == 0) {
            append_session_log("[warning] Queue stopped.");
            finish_queue_run();
        }
        return;
    }

    auto &job = jobs_[static_cast<std::size_t>(job_index)];
    job.state = UiJobState::finishing;
    if (slot.elapsed_valid) {
        job.elapsed_ms = slot.elapsed_timer.elapsed();
    }
    if (succeeded && !output_path.trimmed().isEmpty()) {
        job.output_path = QDir::toNativeSeparators(output_path.trimmed());
        if (job_index == selected_job_index_ && output_path_edit_ != nullptr) {
            const QSignalBlocker blocker(output_path_edit_);
            output_path_edit_->setText(job.output_path);
        }
    }
    job.last_status_message = status_text;
    job.last_details_summary = details_text;
    update_job_file_sizes(job);

    if (succeeded) {
        job.encode_progress_fraction = 1.0;
        job.state = UiJobState::completed;
        job.checked = false;
        job.remaining_ms = 0;
        append_job_log(job_index, "[info] Encode finished successfully.");
    } else if (canceled) {
        job.state = UiJobState::canceled;
        job.checked = false;
        job.efps_display.clear();
        job.speed_display.clear();
        job.remaining_ms = -1;
        append_job_log(job_index, "[warning] Encode canceled.");
    } else {
        job.state = UiJobState::failed;
        job.checked = false;
        job.remaining_ms = -1;
        append_job_log(job_index, "[error] Encode failed.");
    }

    if (succeeded) {
        present_job_terminal_notification(
            job_index,
            slot.notification_run_id,
            true,
            status_text,
            job.output_path
        );
    } else if (canceled) {
        static_cast<void>(job_notification_tracker_.claim_terminal(slot.notification_run_id));
    } else {
        present_job_terminal_notification(
            job_index,
            slot.notification_run_id,
            false,
            status_text,
            job.output_path
        );
    }

    append_job_log(job_index, details_text, false);
    slot.active_job_index = -1;
    slot.notification_run_id = 0;
    slot.elapsed_valid = false;

    if (stop_requested_) {
        if (active_runner_count() == 0) {
            append_session_log("[warning] Queue stopped.");
            finish_queue_run();
        } else {
            refresh_all_views();
        }
        return;
    }

    start_available_queued_jobs();
}

std::filesystem::path MainWindow::qstring_to_path(const QString &text) {
#ifdef _WIN32
    return std::filesystem::path(text.toStdWString());
#else
    return std::filesystem::path(QFile::encodeName(text).constData());
#endif
}

QString MainWindow::path_to_qstring(const std::filesystem::path &path) {
#ifdef _WIN32
    return QDir::toNativeSeparators(QString::fromStdWString(path.native()));
#else
    const auto encoded = path.string();
    return QDir::toNativeSeparators(QFile::decodeName(encoded.c_str()));
#endif
}
