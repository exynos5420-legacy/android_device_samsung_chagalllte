/*
 * android::Region with the KitKat object layout, for the KitKat Mali
 * GLES blob (its only libui imports). KitKat's Region is a bare
 * Vector<Rect> holding the rectangles followed by the bounds (just the
 * bounds when the region is a single rectangle); ICS's Region adds a
 * separate Rect before the vector, so the blob's stack Regions were too
 * small for ICS's libui. libGLES_mali.so is patched to need libuk.so in
 * place of libui.so, so nothing else sees these definitions.
 *
 * The region operations keep a list of non-overlapping rectangles; the
 * blob only uses regions for damage tracking.
 */

#include <stdint.h>
#include <utils/Vector.h>
#include <ui/Rect.h>

namespace android {

class Region {
public:
    Region();
    ~Region();
    void clear();
    Region& set(uint32_t w, uint32_t h);
    Region& orSelf(const Rect& rhs);
    Region& subtractSelf(const Rect& rhs);
    const Rect* getArray(size_t* count) const;

private:
    void store(const Vector<Rect>& rects);
    void rects(Vector<Rect>& out) const;

    Vector<Rect> mStorage;
};

Region::Region() {
    mStorage.add(Rect(0, 0));
}

Region::~Region() {
}

void Region::clear() {
    mStorage.clear();
    mStorage.add(Rect(0, 0));
}

Region& Region::set(uint32_t w, uint32_t h) {
    mStorage.clear();
    mStorage.add(Rect(w, h));
    return *this;
}

/* the rectangles of the region (none when empty) */
void Region::rects(Vector<Rect>& out) const {
    out.clear();
    size_t n = mStorage.size();
    if (n == 1) {
        if (!mStorage[0].isEmpty())
            out.add(mStorage[0]);
    } else {
        for (size_t i = 0; i + 1 < n; i++)
            out.add(mStorage[i]);
    }
}

/* KitKat layout: one rect -> just it; several -> them plus the bounds */
void Region::store(const Vector<Rect>& r) {
    mStorage.clear();
    if (r.size() == 0) {
        mStorage.add(Rect(0, 0));
    } else if (r.size() == 1) {
        mStorage.add(r[0]);
    } else {
        Rect bounds(r[0]);
        for (size_t i = 0; i < r.size(); i++) {
            mStorage.add(r[i]);
            const Rect& a = r[i];
            if (a.left < bounds.left) bounds.left = a.left;
            if (a.top < bounds.top) bounds.top = a.top;
            if (a.right > bounds.right) bounds.right = a.right;
            if (a.bottom > bounds.bottom) bounds.bottom = a.bottom;
        }
        mStorage.add(bounds);
    }
}

/* out = r minus s, as up to four non-overlapping rectangles */
static void subtract(const Rect& r, const Rect& s, Vector<Rect>& out) {
    if (s.left >= r.right || s.right <= r.left ||
            s.top >= r.bottom || s.bottom <= r.top) {
        out.add(r);
        return;
    }
    int32_t top = s.top > r.top ? s.top : r.top;
    int32_t bottom = s.bottom < r.bottom ? s.bottom : r.bottom;
    if (s.top > r.top)
        out.add(Rect(r.left, r.top, r.right, s.top));
    if (s.bottom < r.bottom)
        out.add(Rect(r.left, s.bottom, r.right, r.bottom));
    if (s.left > r.left)
        out.add(Rect(r.left, top, s.left, bottom));
    if (s.right < r.right)
        out.add(Rect(s.right, top, r.right, bottom));
}

Region& Region::subtractSelf(const Rect& rhs) {
    if (rhs.isEmpty())
        return *this;
    Vector<Rect> cur, res;
    rects(cur);
    for (size_t i = 0; i < cur.size(); i++)
        subtract(cur[i], rhs, res);
    store(res);
    return *this;
}

Region& Region::orSelf(const Rect& rhs) {
    if (rhs.isEmpty())
        return *this;
    Vector<Rect> cur, res;
    rects(cur);
    for (size_t i = 0; i < cur.size(); i++)
        subtract(cur[i], rhs, res);
    res.add(rhs);
    store(res);
    return *this;
}

const Rect* Region::getArray(size_t* count) const {
    size_t n = mStorage.size() == 1 ? 1 : mStorage.size() - 1;
    if (count)
        *count = n;
    return mStorage.array();
}

}; // namespace android

/*
 * libgcc helpers the blob resolved through libui.so, which GB's libui happens
 * to export: with DT_NEEDED renamed to libuk.so they must come from here.
 * Referencing them pulls them out of libgcc.a into libuk's exports.
 */
extern "C" int __popcountsi2(unsigned int);
extern "C" const unsigned char __popcount_tab[];
extern "C" void* const kk_libgcc_exports[] __attribute__((used)) = {
    (void*)__popcountsi2,
    (void*)__popcount_tab,
};
