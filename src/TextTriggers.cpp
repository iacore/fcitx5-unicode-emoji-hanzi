#include "TextTriggers.hpp"

#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QTextStream>

namespace {

constexpr const char* kDatePlaceholder = "{{date}}";
constexpr const char* kTimePlaceholder = "{{time}}";
constexpr const char* kDateTimePlaceholder = "{{datetime}}";

// Placeholders are expanded where the trigger is read, so every keystroke on an
// exact trigger reports the clock at that moment rather than at load.
QString expandPlaceholder(const QString& replacement) {
  if (replacement == kDatePlaceholder) {
    return QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
  }
  if (replacement == kTimePlaceholder) {
    return QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
  }
  if (replacement == kDateTimePlaceholder) {
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
  }
  return replacement;
}

std::vector<TextTrigger> loadTextTriggers() {
  std::vector<TextTrigger> triggers;

  QFile file(":/res/text-triggers.tsv");
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    return triggers;
  }

  QTextStream stream(&file);
  stream.setCodec("UTF-8");

  while (!stream.atEnd()) {
    const QString line = stream.readLine();
    if (line.isEmpty() || line.startsWith("# ")) {
      continue;
    }

    const int tab = line.indexOf('\t');
    if (tab <= 0) {
      continue;
    }

    triggers.push_back({line.left(tab), line.mid(tab + 1)});
  }

  return triggers;
}

} // namespace

const std::vector<TextTrigger>& textTriggers() {
  static const std::vector<TextTrigger> triggers = loadTextTriggers();
  return triggers;
}

bool findTextTrigger(const QString& query, QString& replacement) {
  const QString wanted = query.trimmed();

  for (const TextTrigger& trigger : textTriggers()) {
    if (trigger.trigger != wanted) {
      continue;
    }

    replacement = expandPlaceholder(trigger.replacement);
    return true;
  }

  return false;
}
