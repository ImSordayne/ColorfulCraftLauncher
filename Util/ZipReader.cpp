#include "ZipReader.h"
#include <mz.h>
#include <mz_zip.h>
#include <mz_strm.h>
#include <mz_zip_rw.h>
#include <mz_strm_mem.h>
#include "Log.h"

ZipReader::ZipReader(QDir file, QString password) {
    open(file, password);
}

void ZipReader::open(QDir file, QString password) {
    this->file = file, this->password = password;
    void* reader = mz_zip_reader_create();
    int32_t err = mz_zip_reader_open_file(reader, file.absolutePath().toStdString().c_str());
    if (err != MZ_OK) {
        logger->Log(Log::Error, "Can't open ZIP archive file: ", file.absolutePath(), std::endl);
        mz_zip_reader_delete(&reader);
        return;
    }
    
    err = mz_zip_reader_goto_first_entry(reader);
    while(err == MZ_OK) {
        fileInfo info;
        mz_zip_file* file_info = nullptr;
        mz_zip_reader_entry_get_info(reader, &file_info);
        
        if (file_info) {
            bool is_dir = (mz_zip_reader_entry_is_dir(reader) == MZ_OK);
            info.isDirectory = is_dir;
            info.isEncrypted = (file_info->aes_version != 0);
            info.size = file_info->uncompressed_size;
            info.dir = QString::fromStdString('/' + file_info->filename);
            files.push_back(info);
        }
        err = mz_zip_reader_goto_next_entry(reader);
    }

    if(err != MZ_END_OF_LIST) {
        logger->Log(Log::Error, "Error while reading ZIP archive file: ", file.absolutePath(), std::endl);
    }
}

int ZipReader::getOpenErrorCode() { return openErrorCode; }

QList<fileInfo> ZipReader::getFiles(QString path) {
    QList<fileInfo> res;
    for(auto item : files) {
        if(item.dir.path().toStdString()
           .find(path.toStdString()) == 0) {
            res.push_back(item);
        }
    }
    return res;
}

void ZipReader::unZip(QString filePath, QDir outputPath) {
    // if(files.)
}

void ZipReader::setPassword(QString password) { this->password = password; }