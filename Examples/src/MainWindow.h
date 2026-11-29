#pragma once

#include <hpq/Theming.h>

#include <QMainWindow>
#include <memory>
#include <optional>

#include "FwdDecls.h"

namespace hpq::example {

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    // Applies the theme of the entry of comboBox, with hatched fills when checkBox is checked
    // and the smoothing of the entry of antialiasingComboBox, to the window and, with
    // m_window_theming, to the menus, dialogs and tooltips of the application. With the
    // "No theme" entry, or when comboBox has no current entry, removes the theme: Qt draws the
    // window, and the settings of a theme (hachures, smoothing) are disabled.
    void update_theme();

    // Opens a message box about the library, which takes the theme of the window.
    void show_about();

    std::unique_ptr<Ui::MainWindow> m_ui;
    // Installed on the application while the window has a theme.
    std::optional<hpq::WindowTheming> m_window_theming;
};

} // namespace hpq::example
