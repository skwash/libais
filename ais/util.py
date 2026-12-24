"""Helpers for libais."""


def MaybeToNumber(instance):
  """Convert to an int or float if possible."""
  if isinstance(instance, (float, int)) or instance is None:
    return instance

  # Raising and catching is slow, so skip conversions that cannot work.
  if isinstance(instance, str):
    if not instance:
      return instance
    is_int = '.' not in instance
  else:
    is_int = True

  if is_int:
    try:
      return int(instance)
    except (TypeError, ValueError):
      pass

  try:
    return float(instance)
  except (TypeError, ValueError):
    pass

  return instance
