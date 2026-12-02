#pragma once

#include <QHash>
#include <QString>

class QWidget;

namespace lizzie::ui {

/**
 * Minimal UI language layer.
 *
 * The interface is authored with English literals; `translate` maps them to the
 * selected language (Chinese by default, matching the original LizzieYzy default).
 * `localize` walks a widget tree and swaps the visible texts, remembering the
 * English source in a dynamic property so the language can be switched back.
 */
class Lang {
 public:
  enum class Language { Chinese, English };

  static Lang& instance();

  Language language() const { return language_; }
  void setLanguage(Language language);
  static Language languageFromCode(const QString& code);
  static QString code(Language language);

  /** Translate one English literal (falls back to the input). */
  QString t(const QString& english) const;
  bool has(const QString& english) const { return zh_.contains(english); }

  /** Translate the visible texts of a widget tree (actions, buttons, titles). */
  void localize(QWidget* root) const;

  /** Install Qt's own translation (standard buttons, line edits) for the language. */
  static void applyQtTranslations();

  /** Install the application-wide filter that localizes dialogs when shown. */
  static void installAutoLocalize();

 private:
  Lang();

  Language language_ = Language::Chinese;
  QHash<QString, QString> zh_;
};

inline QString trText(const QString& english) { return Lang::instance().t(english); }

}  // namespace lizzie::ui
