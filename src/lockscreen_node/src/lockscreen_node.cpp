#include "lockscreen_node/lockscreen_node.hpp"
#include <QApplication>
#include <QVBoxLayout>    
#include <QGuiApplication>
#include <QScreen>
#include <QTimer>
#include <rclcpp/rclcpp.hpp>
#include <cstdlib>

#ifdef Q_OS_LINUX
#include <X11/Xlib.h>
#include <X11/keysym.h>


#undef KeyPress
#undef KeyRelease
#undef FocusIn
#undef FocusOut
#undef ButtonPress
#undef ButtonRelease
#endif

LockScreenWidget::LockScreenWidget(std::shared_ptr<rclcpp::Node> node, 
                                 const std::string& correct_password,
                                 QWidget *parent)
    : QWidget(parent), node_(node), correct_password_(correct_password)
#ifdef Q_OS_LINUX
    , keyboard_grabbed_(false), x11_display_(nullptr)
#endif

{
    
    setWindowFlags(
        Qt::FramelessWindowHint |
        Qt::WindowStaysOnTopHint |
        Qt::X11BypassWindowManagerHint
    );
    setCursor(Qt::BlankCursor);
    setStyleSheet("background-color: black;");

    // 多屏覆盖
    createWindowsForAllScreens();

    // UI初始化
    initUI();

    // 定时器初始化
    initTimers();

    RCLCPP_INFO(node_->get_logger(), "Lock screen initialized with password length: %zu", correct_password_.length());
}

LockScreenWidget::~LockScreenWidget()
{
    qDeleteAll(secondaryWindows_);
    if (focusGuardTimer) {
        focusGuardTimer->stop();
        delete focusGuardTimer;
    }
#ifdef Q_OS_LINUX
    if (grabTimer) {
        grabTimer->stop();
        delete grabTimer;
    }
    releaseKeyboard();
#endif
}


void LockScreenWidget::initUI()
{
    // 密码输入框
    passwordEdit = new QLineEdit(this);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setMaxLength(64);
    passwordEdit->setStyleSheet("font-size: 32px; padding: 10px; background: white; color: black;");
    passwordEdit->setFocus();

    // 解锁按钮
    unlockButton = new QPushButton(" 解锁", this);
    unlockButton->setStyleSheet("font-size: 28px; padding: 15px;");
    connect(unlockButton, &QPushButton::clicked, this, &LockScreenWidget::onUnlockClicked);
    connect(passwordEdit, &QLineEdit::returnPressed, this, &LockScreenWidget::onUnlockClicked);

    // 错误提示标签
    errorLabel = new QLabel("", this);
    errorLabel->setAlignment(Qt::AlignCenter);
    errorLabel->setStyleSheet("font-size: 24px; color: red; background: transparent;");
    errorLabel->hide();

    // 布局
    QVBoxLayout *layout = new QVBoxLayout(this);
    QLabel *titleLabel = new QLabel(" 系统已锁定\n请输入解锁密码：");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 36px; color: white;");

    layout->addWidget(titleLabel);
    layout->addWidget(passwordEdit);
    layout->addWidget(errorLabel);
    layout->addWidget(unlockButton);
    layout->setAlignment(Qt::AlignCenter);
    setLayout(layout);
}

void LockScreenWidget::initTimers()
{
    // 焦点守护定时器（确保输入框始终聚焦）
    focusGuardTimer = new QTimer(this);
    connect(focusGuardTimer, &QTimer::timeout, this, [this]() {
        if (!isActiveWindow()) {
            activateWindow();
        }
        if (isActiveWindow() && passwordEdit && !passwordEdit->hasFocus()) {
            passwordEdit->setFocus();
        }
    });
    focusGuardTimer->start(500);

#ifdef Q_OS_LINUX
    // 键盘抓取
    grabTimer = new QTimer(this);
    connect(grabTimer, &QTimer::timeout, this, &LockScreenWidget::tryGrabKeyboard);
    grabTimer->start(500);
#endif
}


void LockScreenWidget::createWindowsForAllScreens()
{
    const auto screens = QGuiApplication::screens();
    if (screens.isEmpty()) return;

    // 主屏幕窗口
    setGeometry(screens.first()->geometry());
    showFullScreen();

    // 副屏幕窗口（纯黑色覆盖）
    for (int i = 1; i < screens.size(); ++i) {
        QScreen *screen = screens[i];
        QWidget *cover = new QWidget(nullptr);
        cover->setWindowFlags(
            Qt::FramelessWindowHint |
            Qt::WindowStaysOnTopHint |
            Qt::X11BypassWindowManagerHint |
            Qt::WindowDoesNotAcceptFocus
        );
        cover->setAttribute(Qt::WA_ShowWithoutActivating);
        cover->setAttribute(Qt::WA_X11DoNotAcceptFocus);
        cover->setFocusPolicy(Qt::NoFocus);
        cover->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        cover->setCursor(Qt::BlankCursor);
        cover->setStyleSheet("background-color: black;");
        cover->setGeometry(screen->geometry());
        cover->showFullScreen();
        secondaryWindows_.append(cover);
    }
}

#ifdef Q_OS_LINUX

void LockScreenWidget::tryGrabKeyboard()
{
    if (keyboard_grabbed_) return;

    Display *display = XOpenDisplay(nullptr);
    if (!display) return;

    Window win = static_cast<Window>(this->winId());
    int result = XGrabKeyboard(
        display,
        win,
        False,
        GrabModeAsync,
        GrabModeAsync,
        CurrentTime
    );

    XCloseDisplay(display);

    if (result == GrabSuccess) {
        keyboard_grabbed_ = true;
        RCLCPP_DEBUG(node_->get_logger(), "Keyboard grabbed successfully");
    } else {
        RCLCPP_DEBUG(node_->get_logger(), "Keyboard grab failed (code: %d), retrying...", result);
    }
}


void LockScreenWidget::releaseKeyboard()
{
    if (!keyboard_grabbed_) return;
    Display *display = XOpenDisplay(nullptr);
    if (display) {
        XUngrabKeyboard(display, CurrentTime);
        XSync(display, False);
        XCloseDisplay(display);
        keyboard_grabbed_ = false;
        RCLCPP_DEBUG(node_->get_logger(), "Keyboard released");
    }
}
#endif


void LockScreenWidget::onUnlockClicked()
{
    QString input = passwordEdit->text();
    std::string input_str = input.toStdString();

    if (input_str == correct_password_) {
        RCLCPP_INFO(node_->get_logger(), "Password correct, unlocking...");
        emit unlockRequested();
    } else {
        RCLCPP_WARN(node_->get_logger(), "Incorrect password attempt");
        errorLabel->setText("密码错误，请重新输入");
        errorLabel->show();
        passwordEdit->clear();

        // 确保输入框重新聚焦
        QTimer::singleShot(50, this, [this]() {
            if (passwordEdit) {
                activateWindow();
                passwordEdit->setFocus();
            }
        });
    }
}

// 事件过滤
bool LockScreenWidget::event(QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);

        // 允许输入框已聚焦时的正常按键
        if (passwordEdit && passwordEdit->hasFocus()) {
            return QWidget::event(event);
        }

        int key = keyEvent->key();

        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            if (passwordEdit) {
                passwordEdit->setFocus();
                return true;
            }
        }

        // 屏蔽系统快捷键（F1-F35、Esc、Alt等）
        if ((key >= Qt::Key_F1 && key <= Qt::Key_F35) ||
            key == Qt::Key_Escape ||
            key == Qt::Key_Tab ||
            key == Qt::Key_Alt ||
            key == Qt::Key_Control ||
            key == Qt::Key_Meta ||
            key == Qt::Key_Print ||
            key == Qt::Key_ScrollLock ||
            key == Qt::Key_Pause ||
            key == Qt::Key_Menu) {
            return true;
        }

        QString text = keyEvent->text();
        if (!text.isEmpty() && text[0].isPrint()) {
            if (passwordEdit) {
                passwordEdit->setFocus();
                return true;
            }
        }

        return true;
    }

    return QWidget::event(event);
}

// 主函数
int main(int argc, char *argv[])
{

    std::system("gsettings set org.gnome.mutter overlay-key '' > /dev/null 2>&1");

    
    rclcpp::init(argc, argv);
    auto node = rclcpp::Node::make_shared("lockscreen_node");
    RCLCPP_INFO(node->get_logger(), "Starting lock screen node...");

    node->declare_parameter<std::string>("unlock_password", "123456");
    std::string password = node->get_parameter("unlock_password").as_string();

    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    LockScreenWidget window(node, password);
    QObject::connect(&window, &LockScreenWidget::unlockRequested, [&]() {
#ifdef Q_OS_LINUX
        window.releaseKeyboard();
#endif
        std::system("gsettings reset org.gnome.mutter overlay-key > /dev/null 2>&1");
        app.quit();
    });

    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(node);
    QTimer ros_timer;
    QObject::connect(&ros_timer, &QTimer::timeout, [&executor]() {
        executor.spin_some();
    });
    ros_timer.start(10); 

    
    int result = app.exec();

    
#ifdef Q_OS_LINUX
    window.releaseKeyboard();
#endif
    std::system("gsettings reset org.gnome.mutter overlay-key > /dev/null 2>&1");
    rclcpp::shutdown();
    return result;
}

// 确保MOC处理元对象代码
#include "lockscreen_node.moc"
