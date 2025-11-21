#ifndef SINGLETONIF_H
#define SINGLETONIF_H

class IFaceSingleton
{
public:
    template <class T>
    static T* getInstance()
    {
        return T::getInstance();
    }

private:
    IFaceSingleton() {}
};

#endif // SINGLETONIF_H
