#include "EmojiMartSearch.hpp"

#include <QFile>
#include <QRegularExpression>
#include <QTextStream>
#include <algorithm>
#include <unordered_map>

namespace {

std::vector<EmojiMartEntry> loadEmojiMartEntries() {
  std::vector<EmojiMartEntry> entries;

  QFile file(":/res/emoji-mart.tsv");
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    return entries;
  }

  QTextStream stream(&file);
  stream.setCodec("UTF-8");

  while (!stream.atEnd()) {
    const QString line = stream.readLine();
    if (line.isEmpty() || line.startsWith("# ")) {
      continue;
    }

    const QStringList fields = line.split('\t');
    if (fields.size() != 4) {
      continue;
    }

    entries.push_back({fields[0], fields[1], fields[2], fields[3]});
  }

  return entries;
}

// emoji-mart splits the query with `value.toLowerCase().replace(/(\w)-/, '$1 ')`
// and then on /[\s|,]+/, keeping the first occurrence of each word.
QStringList queryTokens(const QString& query) {
  QString lowered = query.toLower();

  static const QRegularExpression wordHyphen(QStringLiteral("(\\w)-"));
  const QRegularExpressionMatch match = wordHyphen.match(lowered);
  if (match.hasMatch()) {
    lowered.replace(match.capturedStart(), match.capturedLength(), match.captured(1) + QLatin1Char(' '));
  }

  static const QRegularExpression separator(QStringLiteral("[\\s|,]+"));

  QStringList tokens;
  for (const QString& token : lowered.split(separator, Qt::SkipEmptyParts)) {
    if (!tokens.contains(token)) {
      tokens.push_back(token);
    }
  }

  return tokens;
}

// emoji-mart breaks score ties with `a.id.localeCompare(b.id)`. The ids use
// only `_ - +`, digits and lowercase letters, and ICU (and therefore the
// browser) collates those in this order; comparing weights directly keeps the
// order independent of the process locale, which ICU's default would not be.
int idWeight(QChar c) {
  if (c == '_') {
    return 0;
  }
  if (c == '-') {
    return 1;
  }
  if (c == '+') {
    return 2;
  }
  if (c >= '0' && c <= '9') {
    return 3 + (c.unicode() - '0');
  }
  if (c >= 'a' && c <= 'z') {
    return 20 + (c.unicode() - 'a');
  }
  return 100 + c.unicode();
}

int compareEmojiMartIds(const QString& a, const QString& b) {
  const int length = std::min(a.size(), b.size());
  for (int i = 0; i < length; ++i) {
    const int difference = idWeight(a.at(i)) - idWeight(b.at(i));
    if (difference != 0) {
      return difference;
    }
  }
  return a.size() - b.size();
}

} // namespace

const std::vector<EmojiMartEntry>& emojiMartEntries() {
  static const std::vector<EmojiMartEntry> entries = loadEmojiMartEntries();
  return entries;
}

const EmojiMartEntry* findEmojiMartEntry(const QString& native) {
  static const std::unordered_map<std::string, int> byNative = [] {
    std::unordered_map<std::string, int> index;
    const std::vector<EmojiMartEntry>& entries = emojiMartEntries();
    index.reserve(entries.size());
    for (size_t i = 0; i < entries.size(); ++i) {
      index.emplace(entries[i].native.toStdString(), static_cast<int>(i));
    }
    return index;
  }();

  const auto found = byNative.find(native.toStdString());
  if (found == byNative.end()) {
    return nullptr;
  }

  return &emojiMartEntries()[static_cast<size_t>(found->second)];
}

std::vector<EmojiMartMatch> searchEmojiMart(const QString& query, size_t limit) {
  const QStringList tokens = queryTokens(query);
  if (tokens.isEmpty()) {
    return {};
  }

  std::vector<const EmojiMartEntry*> pool;
  pool.reserve(emojiMartEntries().size());
  for (const EmojiMartEntry& entry : emojiMartEntries()) {
    pool.push_back(&entry);
  }

  // emoji-mart ranks by the last token only: its scores object is reset inside
  // the per-token loop, so a multi-word query sorts by where the final word
  // matched, not by a sum.
  std::unordered_map<const EmojiMartEntry*, int> scores;

  for (const QString& token : tokens) {
    if (pool.empty()) {
      break;
    }

    const QString needle = QLatin1Char(',') + token;

    std::vector<const EmojiMartEntry*> kept;
    kept.reserve(pool.size());

    std::unordered_map<const EmojiMartEntry*, int> tokenScores;

    for (const EmojiMartEntry* entry : pool) {
      const int index = entry->search.indexOf(needle);
      if (index < 0) {
        continue;
      }

      kept.push_back(entry);
      tokenScores[entry] = entry->id == token ? 0 : index + 1;
    }

    pool.swap(kept);
    scores.swap(tokenScores);
  }

  std::stable_sort(pool.begin(), pool.end(), [&scores](const EmojiMartEntry* a, const EmojiMartEntry* b) {
    const int aScore = scores[a];
    const int bScore = scores[b];
    if (aScore != bScore) {
      return aScore < bScore;
    }
    return compareEmojiMartIds(a->id, b->id) < 0;
  });

  if (pool.size() > limit) {
    pool.resize(limit);
  }

  std::vector<EmojiMartMatch> matches;
  matches.reserve(pool.size());
  for (const EmojiMartEntry* entry : pool) {
    matches.push_back({entry, scores[entry]});
  }

  return matches;
}

QString emojiMartCompletion(const QString& native, const QString& query) {
  const EmojiMartEntry* entry = findEmojiMartEntry(native);
  if (!entry || query.isEmpty()) {
    return {};
  }

  for (const QString& token : entry->search.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
    if (token.startsWith(query, Qt::CaseInsensitive)) {
      return token;
    }
  }

  return {};
}
