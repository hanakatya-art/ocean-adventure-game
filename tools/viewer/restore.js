export function restoreMaps(buffer, placements, getImage) {
  for (const [id, offset, length] of placements) {
    const bytes = getImage(id);
    if (bytes?.length !== length)
      throw new Error("모델의 이미지 크기가 일치하지 않습니다.");
    buffer.set(bytes, offset);
  }
  return buffer;
}
