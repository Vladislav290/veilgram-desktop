import host


class Locale:
    def __init__(self, language=None):
        self._language = language

    @staticmethod
    def getDefault():
        return Locale()

    def getLanguage(self):
        return self._language or host.language

    def __str__(self):
        return self.getLanguage()