// src/ui/SettingsDialog.cpp

#include "SettingsDialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setObjectName("SettingsDialog");
    setWindowTitle("Settings");
    setModal(true);
    setFixedWidth(420);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 32, 32, 28);
    root->setSpacing(0);

    // ── header ────────────────────────────────────────────────────────────────
    auto* title = new QLabel("Settings", this);
    title->setObjectName("settingsTitle");
    root->addWidget(title);
    root->addSpacing(24);

    // ── section: data ─────────────────────────────────────────────────────────
    auto* sectionLabel = new QLabel("Data", this);
    sectionLabel->setObjectName("settingsSectionLabel");
    root->addWidget(sectionLabel);
    root->addSpacing(10);

    auto* sep = new QFrame(this);
    sep->setObjectName("settingsSep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    root->addWidget(sep);
    root->addSpacing(16);

    // ── danger row ────────────────────────────────────────────────────────────
    auto* row = new QWidget(this);
    auto* hl  = new QHBoxLayout(row);
    hl->setContentsMargins(0, 0, 0, 0);
    hl->setSpacing(16);

    auto* rowText = new QWidget(row);
    auto* rtl     = new QVBoxLayout(rowText);
    rtl->setContentsMargins(0, 0, 0, 0);
    rtl->setSpacing(2);

    auto* rowTitle = new QLabel("Clear all tasks", rowText);
    rowTitle->setObjectName("settingsRowTitle");
    auto* rowDesc  = new QLabel("Permanently deletes every task\nfrom the database. Cannot be undone.", rowText);
    rowDesc->setObjectName("settingsRowDesc");

    rtl->addWidget(rowTitle);
    rtl->addWidget(rowDesc);

    auto* clearBtn = new QPushButton("Delete all", row);
    clearBtn->setObjectName("settingsDangerBtn");
    clearBtn->setFixedHeight(36);

    hl->addWidget(rowText, 1);
    hl->addWidget(clearBtn, 0, Qt::AlignVCenter);
    root->addWidget(row);

    root->addStretch(1);
    root->addSpacing(16);

    // ── close button ──────────────────────────────────────────────────────────
    auto* closeBtn = new QPushButton("Done", this);
    closeBtn->setObjectName("settingsCloseBtn");
    closeBtn->setFixedHeight(38);

    auto* btnRow = new QHBoxLayout;
    btnRow->addStretch(1);
    btnRow->addWidget(closeBtn);
    root->addLayout(btnRow);

    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox confirm(this);
        confirm.setObjectName("confirmDialog");
        confirm.setWindowTitle("Delete all tasks?");
        confirm.setText("This will permanently delete every task in the database.\nThis action cannot be undone.");
        confirm.setIcon(QMessageBox::Warning);
        auto* yes = confirm.addButton("Yes, delete everything", QMessageBox::DestructiveRole);
        confirm.addButton("Cancel", QMessageBox::RejectRole);
        confirm.setDefaultButton(yes);
        confirm.exec();

        if (confirm.clickedButton() == yes)
            emit clearDatabaseRequested();
    });
}