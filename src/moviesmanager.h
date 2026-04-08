#ifndef MOVIESMANAGER_H
#define MOVIESMANAGER_H

#include <QObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QQmlEngine>

#include "movieslistmodel.h"
#include "moviesfilter.h"


class MoviesManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(MoviesFilter* moviesFilter MEMBER moviesFilter CONSTANT)
    Q_PROPERTY(MoviesListModel* favorites MEMBER favorites CONSTANT)
    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)

public:

    static MoviesManager *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
    {
        Q_UNUSED(jsEngine)
        Q_ASSERT(qmlEngine);
        qmlEngine->setObjectOwnership(&MoviesManager::instance(),
                                      QQmlEngine::CppOwnership);
        return &MoviesManager::instance();

    }

    Q_INVOKABLE void getMovies(QString title);
    Q_INVOKABLE void setMovieInfo(QString id, int row);

    bool isLoading() const { return m_loading; }



    static MoviesManager &instance()
    {
        static MoviesManager instance;
        return instance;
    }


signals:
    void plotRecieved(QString plot, QString actors, QString runtime, QString director);
    void movieExistsAlready();
    void movieAdded(QString title);
    void saveMovies();
    void loadingChanged();
    void networkError(QString message);

private:

    explicit MoviesManager(QObject *parent = nullptr);

    void setLoading(bool loading) {
        if (m_loading == loading) return;
        m_loading = loading;
        emit loadingChanged();
    }

    QNetworkAccessManager* manager{nullptr};
    QNetworkRequest* request {nullptr};
    MoviesListModel *movies;
    MoviesListModel* favorites;
    MoviesFilter *moviesFilter;
    bool m_loading = false;

};

#endif // MOVIESMANAGER_H
