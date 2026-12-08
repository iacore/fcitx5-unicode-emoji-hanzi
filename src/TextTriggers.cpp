#include "TextTriggers.hpp"

#include <QDate>
#include <QFile>
#include <QTextStream>

namespace {

constexpr const char* kDatePlaceholder = "{{date}}";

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

    replacement = trigger.replacement;
    if (replacement == kDatePlaceholder) {
      replacement = QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
    }

    return true;
  }

  return false;
}
