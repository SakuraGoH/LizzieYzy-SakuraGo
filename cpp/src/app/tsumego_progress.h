#pragma once

#include <QMap>
#include <QString>
#include <QStringList>

namespace lizzie {

/** Per-file solved state for the tsumego browser, stored as JSON. */
class TsumegoProgress {
 public:
  explicit TsumegoProgress(QString file);

  bool load();
  bool save() const;

  bool isSolved(const QString& name) const;
  void setSolved(const QString& name, bool solved);
  bool has(const QString& name) const;
  int solvedCount() const;

 private:
  QString file_;
  QMap<QString, bool> entries_;
};

}  // namespace lizzie
