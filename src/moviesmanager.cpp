#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>

#include "moviesmanager.h"

MoviesManager::MoviesManager(QObject *parent)
    : QObject(parent)
{
    movies = new MoviesListModel(this);
    moviesFilter = new MoviesFilter(this);

    favorites = new MoviesListModel(this);
    manager = new QNetworkAccessManager(this);
    request = new QNetworkRequest();

    moviesFilter->setSourceModel(movies);

    connect(favorites, &MoviesListModel::titleExists,
            this, &MoviesManager::movieExistsAlready);

    connect(favorites, &MoviesListModel::titleAdded,
            this, &MoviesManager::movieAdded);

    connect(this, &MoviesManager::saveMovies,
            this, [this](){
        favorites->saveMovies();
    });

    favorites->loadMovies();

}

void MoviesManager::getMovies(QString title)
{
    setLoading(true);

    request->setUrl(QUrl(
        QString("https://www.omdbapi.com/?apiKey=%1&s=%2").arg("7a077fb8", title)));
    request->setHeader(QNetworkRequest::ContentTypeHeader,
                       "application/json");

    QNetworkReply* reply = manager->get(*request);

    QObject::connect(reply, &QNetworkReply::finished,[reply, this]() {
        setLoading(false);

        if (reply->error() != QNetworkReply::NoError) {
            emit networkError("Network error: " + reply->errorString());
            reply->deleteLater();
            return;
        }

        QByteArray responseBytes = reply->readAll();
        QJsonParseError parseError;
        QJsonDocument json = QJsonDocument::fromJson(responseBytes, &parseError);

        if (parseError.error != QJsonParseError::NoError) {
            emit networkError("Failed to parse response");
            reply->deleteLater();
            return;
        }

        if (json["Response"].toString() == "False") {
            emit networkError(json["Error"].toString());
            movies->setMovies({});
            reply->deleteLater();
            return;
        }

        QList<MoviesListModel::MovieInfo> totalMovies;
        QJsonArray listofMovies = json["Search"].toArray();
        for (auto movie: listofMovies) {
            QJsonObject movieObj = movie.toObject();
            MoviesListModel::MovieInfo movieInfo;
            movieInfo.title = movieObj["Title"].toString();
            movieInfo.poster = movieObj["Poster"].toString();
            movieInfo.type = movieObj["Type"].toString();
            movieInfo.year = movieObj["Year"].toString();
            movieInfo.id = movieObj["imdbID"].toString();
            totalMovies.append(movieInfo);
        }

        movies->setMovies(totalMovies);
        reply->deleteLater();
    });
}

void MoviesManager::setMovieInfo(QString id, int row)
{
    request->setUrl(QUrl(
        QString("https://www.omdbapi.com/?apiKey=%1&i=%2").arg(
            "7a077fb8", id)));
    request->setHeader(QNetworkRequest::ContentTypeHeader,
                       "application/json");

    QNetworkReply* reply = manager->get(*request);

    QObject::connect(reply, &QNetworkReply::finished,[reply, row, this]() {
        if (reply->error() != QNetworkReply::NoError) {
            emit networkError("Could not load movie details");
            reply->deleteLater();
            return;
        }

        QByteArray responseBytes = reply->readAll();
        QJsonParseError parseError;
        QJsonDocument json = QJsonDocument::fromJson(responseBytes, &parseError);

        if (parseError.error != QJsonParseError::NoError) {
            emit networkError("Failed to parse movie details");
            reply->deleteLater();
            return;
        }

        QString plot = json["Plot"].toString();
        QString actors = json["Actors"].toString();
        QString runtime = json["Runtime"].toString();
        QString director = json["Director"].toString();

        emit plotRecieved(plot, actors, runtime, director);
        reply->deleteLater();
    });
}




