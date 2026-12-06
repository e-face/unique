#ifndef WINDOWCHROME_H
#define WINDOWCHROME_H

//----------------------------------------------

/**
 * @brief Custom caption for every top-level window except the main one.
 *        The main window builds its own bar (menu plus buttons). Dialogs,
 *        message boxes and the Qt file dialog get the same bar here.
 */
class WindowChrome
{
public:
    static void install();
};

#endif // WINDOWCHROME_H
