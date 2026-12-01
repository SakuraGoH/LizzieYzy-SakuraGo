#pragma once

#include <QString>

namespace lizzie::ui {

/** Tiny sound helper (Windows PlaySound) for stone placement effects. */
class Sound {
 public:
  static void playStone(const QString& soundDirectory, bool black);
  static bool available(const QString& soundDirectory);
};

}  // namespace lizzie::ui
