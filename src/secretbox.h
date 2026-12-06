#ifndef SECRETBOX_H
#define SECRETBOX_H

//----------------------------------------------
#include <QString>

//----------------------------------------------

/**
 * @brief Secrets stored in program and project settings.
 *
 * The key is not written anywhere. It is derived from this computer
 * (firmware id, system disk, and the OS machine id). A copied settings
 * file does not open on another computer.
 */
class SecretBox
{
public:
    static bool isSealed(const QString &stored);
    /** Empty stays empty. An already sealed value is returned unchanged. */
    static QString seal(const QString &plain);
    /**
     * @brief Plaintext.
     * Unsealed text is returned as-is (an old settings file).
     * When @p ok is set, it is false only if the value was sealed and
     * this computer could not open it.
     */
    static QString open(const QString &stored, bool *ok = 0);

private:
    SecretBox();
};

#endif // SECRETBOX_H
