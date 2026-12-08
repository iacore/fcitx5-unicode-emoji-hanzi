// What a search query resolves to, without an emoji picker window or an input
// method in the way. Prints each source's answer in the order the picker
// consults it: the picker's text triggers, Lean 4 abbreviations, emoji as
// bsky.app's picker searches them (emoji-mart), then Unicode character names.
//
//   search-verify pi              # every source's answer
//   search-verify --time pi       # the same, plus what the Unicode scan costs

#include "EmojiMartSearch.hpp"
#include "LeanSymbols.hpp"
#include "TextTriggers.hpp"
#include "UnicodeSearch.hpp"
#include <QCoreApplication>
#include <chrono>
#include <cstdio>

static void printTrigger(const QString& query) {
  QString replacement;
  if (findTextTrigger(query, replacement)) {
    std::printf("trigger %-22s -> %s\n", query.toUtf8().constData(), replacement.toUtf8().constData());
  } else {
    std::printf("trigger %-22s no exact match\n", query.toUtf8().constData());
  }
}

static void printLean(const QString& query) {
  std::printf("lean  %-24s ", query.toUtf8().constData());

  if (const LeanSymbol* exact = findExactLeanSymbol(query)) {
    std::printf("exact: %s -> %s\n", exact->abbreviation.c_str(), exact->symbol.c_str());
  } else {
    std::printf("no exact match\n");
  }

  std::vector<const LeanSymbol*> prefix;
  searchLeanSymbols(query, prefix, 8);
  for (const LeanSymbol* symbol : prefix) {
    std::printf("      prefix: %s -> %s\n", symbol->abbreviation.c_str(), symbol->symbol.c_str());
  }
}

static void printEmoji(const QString& query, size_t limit) {
  const std::vector<EmojiMartMatch> matches = searchEmojiMart(query, limit);
  std::printf("emoji %-23s %zu match(es)\n", query.toUtf8().constData(), matches.size());

  for (const EmojiMartMatch& match : matches) {
    std::printf("      %-24s %s  %s\n", match.entry->id.toUtf8().constData(), match.entry->native.toUtf8().constData(),
                match.entry->name.toUtf8().constData());
  }
}

static void printUnicode(const QString& query, size_t limit, bool time) {
  const auto start = std::chrono::steady_clock::now();
  const std::vector<UnicodeMatch> matches = searchUnicode(query, limit);
  const auto end = std::chrono::steady_clock::now();

  const double millis = std::chrono::duration<double, std::milli>(end - start).count();
  std::printf("unicode %-21s %zu match(es) in %.1f ms\n", query.toUtf8().constData(), matches.size(), millis);

  if (!time) {
    return;
  }

  for (const UnicodeMatch& match : matches) {
    std::printf("      U+%04X %-40s %s\n", match.codePoint, match.name.toUtf8().constData(), QString::fromUcs4(&match.codePoint, 1).toUtf8().constData());
  }
}

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QCoreApplication::setApplicationName("search-verify");

  bool time = false;
  QStringList queries;
  for (int i = 1; i < argc; ++i) {
    const QString argument = QString::fromLocal8Bit(argv[i]);
    if (argument == "--time") {
      time = true;
    } else {
      queries.push_back(argument);
    }
  }

  if (queries.isEmpty()) {
    std::fprintf(stderr, "usage: search-verify [--time] QUERY...\n");
    return 2;
  }

  std::printf("lean4 table: %zu abbreviations\n", leanSymbols().size());
  std::printf("emoji-mart table: %zu emoji\n", emojiMartEntries().size());
  std::printf("text triggers: %zu\n", textTriggers().size());

  for (const QString& query : queries) {
    printTrigger(query);
    printLean(query);
    printEmoji(query, 8);
    printUnicode(query, 10, time);
  }

  return 0;
}
