#pragma once

#include <QString>
#include <vector>

// A mnemonic the picker knows besides character names: an XCompose sequence
// (`so` for §) or an espanso trigger (`a-` for ā, `\date` for today).
struct TextTrigger {
  QString trigger;
  QString replacement;
};

// The whole table, read once from :/res/text-triggers.tsv.
const std::vector<TextTrigger>& textTriggers();

// True and fills `replacement` when `query` is a trigger. Trailing whitespace
// is ignored, so the espanso spelling `a- ` works; matching is otherwise exact
// and case sensitive. `{{date}}`, `{{time}}` and `{{datetime}}` are expanded at
// call time.
bool findTextTrigger(const QString& query, QString& replacement);
