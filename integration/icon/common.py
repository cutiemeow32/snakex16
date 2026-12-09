from collections.abc import Iterator
from os import path
from PIL import Image
from abc import ABC, abstractmethod
from typing import Self, Iterable, TYPE_CHECKING #, Any
if TYPE_CHECKING:
    from _typeshed import SupportsKeysAndGetItem
scriptdir = path.realpath(path.dirname(__file__))
#else:
    #SupportsKeysAndGetItem = Any
class ImageDict(dict[int, Image.Image]):
    def __enter__(self) -> Self:
        return self
    def __exit__(self) -> None:
        self.close_images()
    def close_images(self) -> None:
        to_close = [*self.values()]
        self.clear()
        try:
            while True:
                to_close.pop().close()
        except IndexError:
            pass
    def __del__(self) -> None:
        self.close_images()
    def __init__(self, input: Iterable[tuple[int, Image.Image]]|SupportsKeysAndGetItem[int, Image.Image] = {}) -> None:
        super().__init__(input)

in_images: ImageDict = ImageDict({})

class ImageSourceBase(ABC):
    @property
    def should_write(self) -> bool:
        return True
    image: Image.Image | None = None
    size: int
    def __del__(self) -> None:
        self.close()
    def __enter__(self) -> Self:
        return self
    def __exit__(self, exc_type, exc_value, traceback) -> None:
        self.close()
    def close(self) -> None:
        image = self.image
        self.image = None
        if image != None:
            image.close()
    @abstractmethod
    def load_image(self) -> Image.Image:
        pass
    def __init__(self, size: int) -> None:
        self.size = size
class RealImageSource(ImageSourceBase):
    path: str
    def load_image(self) -> Image.Image:
        image = Image.open(path.join(scriptdir, self.path))
        w, h = image.size
        self.size = max(w, h)
        x = (self.size - w) // 2
        y = (self.size - h) // 2
        self.image = Image.new(image.mode, (self.size, self.size), (0, 0, 0, 0))
        self.image.paste(image, (x, y))
        image.close()
        return self.image
    def __init__(self, path: str, size: int|None = None) -> None:
        super().__init__(size or 0)
        self.path = path
class GeneratedImageSource(ImageSourceBase):
    _should_write: bool
    @property
    def should_write(self) -> bool:
        return self._should_write
    def load_image(self) -> Image.Image:
        self.image = in_images[self.source_size].copy().resize((self.size, self.size), Image.Resampling.NEAREST if self.nearest_resampling else Image.Resampling.BICUBIC)
        return self.image
    source_size: int
    nearest_resampling: bool
    def __init__(self, source_size: int, dest_size: int, nearest_resampling: bool, write: bool = True) -> None:
        super().__init__(dest_size)
        self.source_size = source_size
        self.nearest_resampling = nearest_resampling
        self._should_write = write

ImageSource = RealImageSource | GeneratedImageSource

class ImageSourceQueue(list[ImageSource]):
    def __init__(self, input: Iterable[ImageSource] = []) -> None:
        super().__init__(input)
    def close(self) -> None:
        try:
            while True:
                self.pop().close()
        except IndexError:
            pass
    def __iter__(self) -> Iterator[RealImageSource | GeneratedImageSource]:
        while len(self) > 0:
            yield self[0]
            self = self[1:]