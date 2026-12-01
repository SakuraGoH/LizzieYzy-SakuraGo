#include "ui/board_editor_dialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/board_renderer.h"

namespace lizzie::ui {

BoardEditorDialog::BoardEditorDialog(int width, int height, QWidget* parent)
    : QDialog(parent), board_(width, height) {
  setWindowTitle(QStringLiteral("Set up position"));
  resize(620, 700);

  auto* layout = new QVBoxLayout(this);
  renderer_ = new BoardRenderer(this);
  renderer_->setBoard(&board_);
  layout->addWidget(renderer_, 1);

  auto* row = new QHBoxLayout();
  auto* black = new QPushButton(QStringLiteral("Black stone"), this);
  auto* white = new QPushButton(QStringLiteral("White stone"), this);
  auto* erase = new QPushButton(QStringLiteral("Erase"), this);
  auto* clear = new QPushButton(QStringLiteral("Clear board"), this);
  row->addWidget(black);
  row->addWidget(white);
  row->addWidget(erase);
  row->addWidget(clear);
  layout->addLayout(row);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  connect(black, &QPushButton::clicked, this, [this]() { setTool(Stone::Black); });
  connect(white, &QPushButton::clicked, this, [this]() { setTool(Stone::White); });
  connect(erase, &QPushButton::clicked, this, [this]() { setTool(Stone::Empty); });
  connect(clear, &QPushButton::clicked, this, [this]() {
    board_.clear();
    renderer_->update();
  });

  setTool(Stone::Black);
}

void BoardEditorDialog::setInitialPosition(const BoardData& data) {
  board_.replaceData(data);
  renderer_->update();
}

void BoardEditorDialog::setTool(Stone color) {
  const bool editing = true;
  renderer_->setEditMode(editing, color);
}

}  // namespace lizzie::ui
