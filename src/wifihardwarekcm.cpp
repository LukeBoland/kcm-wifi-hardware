#include "wifihardwarekcm.h"

#include <KAuth/Action>
#include <KAuth/ExecuteJob>
#include <KPluginFactory>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>

K_PLUGIN_CLASS_WITH_JSON(WifiHardwareKcm, "kcm_wifi_hardware.json")

WifiHardwareKcm::WifiHardwareKcm(QObject *parent, const KPluginMetaData &data)
    : KQuickConfigModule(parent, data)
{
    setButtons(Help);
    refresh();
}

QStringList WifiHardwareKcm::interfaces() const { return m_interfaces; }
QString WifiHardwareKcm::currentInterface() const { return m_currentInterface; }
QVariantMap WifiHardwareKcm::adapterInfo() const { return m_adapterInfo; }
QVariantList WifiHardwareKcm::moduleParameters() const { return m_moduleParameters; }
bool WifiHardwareKcm::powerSave() const { return m_powerSave; }
int WifiHardwareKcm::txPowerLevel() const { return m_txPowerLevel; }
bool WifiHardwareKcm::wowlanMagicPacket() const { return m_wowlanMagicPacket; }
bool WifiHardwareKcm::groOffload() const { return m_groOffload; }
int WifiHardwareKcm::preferredBand() const { return m_preferredBand; }
int WifiHardwareKcm::roamingAggressiveness() const { return m_roamingAggressiveness; }
QString WifiHardwareKcm::statusMessage() const { return m_statusMessage; }

void WifiHardwareKcm::setCurrentInterface(const QString &iface)
{
    if (m_currentInterface == iface || !m_interfaces.contains(iface)) {
        return;
    }
    m_currentInterface = iface;
    m_pendingParamsByModule.clear();
    Q_EMIT currentInterfaceChanged();
    loadAdapterInfo();
    loadModuleParameters();
    loadRuntimeState();
}

void WifiHardwareKcm::setPowerSave(bool enabled)
{
    if (m_powerSave != enabled) {
        m_powerSave = enabled;
        Q_EMIT runtimeStateChanged();
    }
}

void WifiHardwareKcm::setTxPowerLevel(int level)
{
    if (m_txPowerLevel != level) {
        m_txPowerLevel = level;
        Q_EMIT runtimeStateChanged();
    }
}

void WifiHardwareKcm::setWowlanMagicPacket(bool enabled)
{
    if (m_wowlanMagicPacket != enabled) {
        m_wowlanMagicPacket = enabled;
        Q_EMIT runtimeStateChanged();
    }
}

void WifiHardwareKcm::setGroOffload(bool enabled)
{
    if (m_groOffload != enabled) {
        m_groOffload = enabled;
        Q_EMIT runtimeStateChanged();
    }
}

void WifiHardwareKcm::setPreferredBand(int band)
{
    if (m_preferredBand != band) {
        m_preferredBand = band;
        Q_EMIT runtimeStateChanged();
    }
}

void WifiHardwareKcm::setRoamingAggressiveness(int level)
{
    if (m_roamingAggressiveness != level) {
        m_roamingAggressiveness = level;
        Q_EMIT runtimeStateChanged();
    }
}

void WifiHardwareKcm::refresh()
{
    loadInterfaces();
    if (!m_currentInterface.isEmpty()) {
        loadAdapterInfo();
        loadModuleParameters();
        loadRuntimeState();
    }
}

void WifiHardwareKcm::setParameterValue(const QString &module, const QString &name, const QVariant &value)
{
    QVariantMap modMap = m_pendingParamsByModule.value(module).toMap();
    modMap.insert(name, value);
    m_pendingParamsByModule.insert(module, modMap);

    for (int i = 0; i < m_moduleParameters.size(); ++i) {
        QVariantMap entry = m_moduleParameters[i].toMap();
        if (entry.value(QStringLiteral("module")).toString() == module
            && entry.value(QStringLiteral("name")).toString() == name) {
            entry.insert(QStringLiteral("value"), value);
            m_moduleParameters[i] = entry;
            break;
        }
    }
    Q_EMIT moduleParametersChanged();
}

void WifiHardwareKcm::saveAndApply(bool reloadModule)
{
    const QString driver = m_adapterInfo.value(QStringLiteral("driver")).toString();
    if (driver.isEmpty()) {
        m_statusMessage = QStringLiteral("No active kernel driver detected.");
        Q_EMIT statusMessageChanged();
        return;
    }

    KAuth::Action action(QStringLiteral("org.kde.kcm.wifihardware.helper.apply"));
    action.setHelperId(QStringLiteral("org.kde.kcm.wifihardware.helper"));
    action.setArguments({
        {QStringLiteral("interface"), m_currentInterface},
        {QStringLiteral("phy"), m_adapterInfo.value(QStringLiteral("phy")).toString()},
        {QStringLiteral("driver"), driver},
        {QStringLiteral("holders"), m_adapterInfo.value(QStringLiteral("holders")).toStringList()},
        {QStringLiteral("parametersByModule"), m_pendingParamsByModule},
        {QStringLiteral("powerSave"), m_powerSave},
        {QStringLiteral("txPowerLevel"), m_txPowerLevel},
        {QStringLiteral("wowlanMagicPacket"), m_wowlanMagicPacket},
        {QStringLiteral("groOffload"), m_groOffload},
        {QStringLiteral("preferredBand"), m_preferredBand},
        {QStringLiteral("roamingAggressiveness"), m_roamingAggressiveness},
        {QStringLiteral("reloadModule"), reloadModule},
    });

    auto *job = action.execute();
    connect(job, &KJob::result, this, [this](KJob *completedJob) {
        if (completedJob->error()) {
            m_statusMessage = QStringLiteral("Failed: ") + completedJob->errorString();
        } else {
            m_statusMessage = QStringLiteral("Settings applied (iw / ethtool / iwd / modprobe.d).");
            m_pendingParamsByModule.clear();
            refresh();
        }
        Q_EMIT statusMessageChanged();
    });
    job->start();
}

void WifiHardwareKcm::loadInterfaces()
{
    QStringList found;
    QDir netDir(QStringLiteral("/sys/class/net"));
    for (const QString &entry : netDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (QFileInfo::exists(netDir.filePath(entry + QStringLiteral("/wireless")))) {
            found.append(entry);
        }
    }

    m_interfaces = found;
    Q_EMIT interfacesChanged();

    if (!m_interfaces.contains(m_currentInterface)) {
        m_currentInterface = m_interfaces.isEmpty() ? QString() : m_interfaces.first();
        Q_EMIT currentInterfaceChanged();
    }
}

void WifiHardwareKcm::loadAdapterInfo()
{
    QVariantMap info;
    const QString modLink = QStringLiteral("/sys/class/net/%1/device/driver/module").arg(m_currentInterface);
    const QString driver = QFileInfo(modLink).symLinkTarget().section(QLatin1Char('/'), -1);
    info.insert(QStringLiteral("driver"), driver);

    QFile phyFile(QStringLiteral("/sys/class/net/%1/phy80211/name").arg(m_currentInterface));
    if (phyFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        info.insert(QStringLiteral("phy"), QString::fromUtf8(phyFile.readAll()).trimmed());
    }

    QStringList holders;
    if (!driver.isEmpty()) {
        QDir holdersDir(QStringLiteral("/sys/module/%1/holders").arg(driver));
        holders = holdersDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    }
    info.insert(QStringLiteral("holders"), holders);

    const QString ethtoolOut = runCommand(QStringLiteral("ethtool"), {QStringLiteral("-i"), m_currentInterface});
    for (const QString &line : ethtoolOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const int idx = line.indexOf(QLatin1Char(':'));
        if (idx > 0) {
            const QString key = line.left(idx).trimmed();
            const QString val = line.mid(idx + 1).trimmed();
            if (key == QStringLiteral("firmware-version")) {
                info.insert(QStringLiteral("firmware"), val);
            } else if (key == QStringLiteral("bus-info")) {
                info.insert(QStringLiteral("busInfo"), val);
            }
        }
    }

    m_adapterInfo = info;
    Q_EMIT adapterInfoChanged();
}

void WifiHardwareKcm::loadModuleParameters()
{
    m_moduleParameters.clear();
    const QString driver = m_adapterInfo.value(QStringLiteral("driver")).toString();
    if (driver.isEmpty()) {
        Q_EMIT moduleParametersChanged();
        return;
    }

    loadParametersForModule(driver);
    for (const QString &holder : m_adapterInfo.value(QStringLiteral("holders")).toStringList()) {
        loadParametersForModule(holder);
    }

    Q_EMIT moduleParametersChanged();
}

void WifiHardwareKcm::loadParametersForModule(const QString &moduleName)
{
    const QString modinfoOut = runCommand(QStringLiteral("modinfo"), {QStringLiteral("-p"), moduleName});
    const QRegularExpression re(QStringLiteral("^([^:]+):(.*)\\(([^()]+)\\)\\s*$"));

    for (const QString &line : modinfoOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const auto match = re.match(line);
        if (!match.hasMatch()) {
            continue;
        }
        const QString name = match.captured(1).trimmed();
        const QString desc = match.captured(2).trimmed();
        const QString type = match.captured(3).trimmed();

        QString currentVal;
        QFile paramFile(QStringLiteral("/sys/module/%1/parameters/%2").arg(moduleName, name));
        if (paramFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            currentVal = QString::fromUtf8(paramFile.readAll()).trimmed();
        }

        QVariant parsedVal = currentVal;
        if (type == QStringLiteral("bool")) {
            parsedVal = (currentVal == QStringLiteral("Y") || currentVal == QStringLiteral("1"));
        } else if (type == QStringLiteral("int") || type == QStringLiteral("uint")) {
            parsedVal = currentVal.toInt();
        }

        m_moduleParameters.append(QVariantMap{
            {QStringLiteral("module"), moduleName},
            {QStringLiteral("name"), name},
            {QStringLiteral("description"), desc},
            {QStringLiteral("type"), type},
            {QStringLiteral("value"), parsedVal},
        });
    }
}

void WifiHardwareKcm::loadRuntimeState()
{
    const QString psOut = runCommand(QStringLiteral("iw"), {QStringLiteral("dev"), m_currentInterface, QStringLiteral("get"), QStringLiteral("power_save")});
    m_powerSave = psOut.contains(QStringLiteral("on"), Qt::CaseInsensitive);

    const QString phy = m_adapterInfo.value(QStringLiteral("phy")).toString();
    if (!phy.isEmpty()) {
        const QString wolOut = runCommand(QStringLiteral("iw"), {QStringLiteral("phy"), phy, QStringLiteral("wowlan"), QStringLiteral("show")});
        m_wowlanMagicPacket = wolOut.contains(QStringLiteral("magic-packet"), Qt::CaseInsensitive);
    }

    const QString ethOut = runCommand(QStringLiteral("ethtool"), {QStringLiteral("-k"), m_currentInterface});
    for (const QString &line : ethOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        if (line.startsWith(QStringLiteral("generic-receive-offload:"))) {
            m_groOffload = line.contains(QStringLiteral("on"));
            break;
        }
    }

    QSettings iwdConf(QStringLiteral("/etc/iwd/main.conf"), QSettings::IniFormat);
    const double mod6 = iwdConf.value(QStringLiteral("Rank/BandModifier6Ghz"), 1.0).toDouble();
    const double mod5 = iwdConf.value(QStringLiteral("Rank/BandModifier5Ghz"), 1.0).toDouble();
    const double mod24 = iwdConf.value(QStringLiteral("Rank/BandModifier2_4Ghz"), 1.0).toDouble();
    if (mod6 > 1.5 && mod5 > 1.5) {
        m_preferredBand = 4; // 5/6 GHz
    } else if (mod6 > 1.5) {
        m_preferredBand = 3; // 6 GHz
    } else if (mod5 > 1.5) {
        m_preferredBand = 2; // 5 GHz
    } else if (mod24 > 1.5) {
        m_preferredBand = 1; // 2.4 GHz
    } else {
        m_preferredBand = 0; // No preference
    }

    const int roam = iwdConf.value(QStringLiteral("General/RoamThreshold"), -75).toInt();
    if (roam <= -83) m_roamingAggressiveness = 0;
    else if (roam <= -78) m_roamingAggressiveness = 1;
    else if (roam <= -73) m_roamingAggressiveness = 2;
    else if (roam <= -68) m_roamingAggressiveness = 3;
    else m_roamingAggressiveness = 4;

    Q_EMIT runtimeStateChanged();
}

QString WifiHardwareKcm::runCommand(const QString &program, const QStringList &args) const
{
    QProcess proc;
    proc.start(program, args);
    if (!proc.waitForFinished(3000)) {
        return {};
    }
    return QString::fromUtf8(proc.readAllStandardOutput());
}

#include "wifihardwarekcm.moc"
