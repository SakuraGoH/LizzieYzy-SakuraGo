#include "ui/sound.h"

#include <QDir>
#include <QFileInfo>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

namespace lizzie::ui {

bool Sound::available(const QString& soundDirectory) {
  const QDir dir(soundDirectory);
  return QFileInfo::exists(dir.filePath(QStringLiteral("1.wav"))) ||
         QFileInfo::exists(dir.filePath(QStringLiteral("2.wav")));
}

void Sound::playStone(const QString& soundDirectory, bool black) {
#ifdef _WIN32
  const QDir dir(soundDirectory);
  const QString preferred = dir.filePath(black ? QStringLiteral("1.wav")
                                               : QStringLiteral("2.wav"));
  const QString fallback = dir.filePath(QStringLiteral("0.wav"));
  const QString file = QFileInfo::exists(preferred) ? preferred : fallback;
  if (!QFileInfo::exists(file)) return;
  PlaySoundW(reinterpret_cast<const wchar_t*>(file.utf16()), nullptr,
             SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#else
  Q_UNUSED(soundDirectory);
  Q_UNUSED(black);
#endif
}

}  // namespace lizzie::ui
