#include "app/tsumego_progress.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace lizzie {

TsumegoProgress::TsumegoProgress(QString file) : file_(std::move(file)) {}

bool TsumegoProgress::load() {
  QFile input(file_);
  if (!input.open(QIODevice::ReadOnly)) return false;
  const QJsonDocument document = QJsonDocument::fromJson(input.readAll());
  if (!document.isObject()) return false;
  const QJsonObject object = document.object();
  entries_.clear();
  for (auto it = object.begin(); it != object.end(); ++it) {
    entries_.insert(it.key(), it.value().toBool());
  }
  return true;
}

bool TsumegoProgress::save() const {
  QJsonObject object;
  for (auto it = entries_.begin(); it != entries_.end(); ++it) {
    object.insert(it.key(), it.value());
  }
  QFile output(file_);
  if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
  output.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
  return true;
}

bool TsumegoProgress::isSolved(const QString& name) const {
  return entries_.value(name, false);
}

void TsumegoProgress::setSolved(const QString& name, bool solved) {
  entries_.insert(name, solved);
}

bool TsumegoProgress::has(const QString& name) const { return entries_.contains(name); }

int TsumegoProgress::solvedCount() const {
  int count = 0;
  for (auto it = entries_.begin(); it != entries_.end(); ++it) {
    if (it.value()) ++count;
  }
  return count;
}

}  // namespace lizzie
